#include "core/coordinator/RegistrationSystem.h"

#include <algorithm>
#include <utility>

// Owner: Trần Văn Phú (PHU-04, PHU-05, PHU-06)

namespace dsa {

namespace {

bool containsString(const std::vector<std::string>& items, const std::string& target) {
    return std::find(items.begin(), items.end(), target) != items.end();
}

void removeString(std::vector<std::string>& items, const std::string& target) {
    items.erase(std::remove(items.begin(), items.end(), target), items.end());
}

void removeWaitlistRecord(std::vector<WaitlistRegistration>& items, const std::string& maLop) {
    items.erase(std::remove_if(items.begin(), items.end(),
                               [&maLop](const WaitlistRegistration& r) {
                                   return r.maLop == maLop;
                               }),
                items.end());
}

}  // namespace

RegistrationSystem::RegistrationSystem() : courseLookup_(courseStore_) {}

RegistrationSystem::~RegistrationSystem() {
    // Giải phóng Waitlist* của từng lớp trước khi CourseStore hủy bản ghi LopHocPhan gốc.
    courseStore_.forEach([](const std::string&, LopHocPhan* lop) {
        if (lop != nullptr && lop->waitlist != nullptr) {
            delete lop->waitlist;
            lop->waitlist = nullptr;
            lop->waitlistSize = 0;
        }
    });
}

CourseStore& RegistrationSystem::courseStore() {
    return courseStore_;
}

const CourseStore& RegistrationSystem::courseStore() const {
    return courseStore_;
}

OperationLog& RegistrationSystem::operationLog() {
    return operationLog_;
}

const OperationLog& RegistrationSystem::operationLog() const {
    return operationLog_;
}

void RegistrationSystem::setHooks(CoreHooks hooks) {
    hooks_ = std::move(hooks);
}

HoSoSinhVien* RegistrationSystem::resolveStudent(const std::string& mssv) {
    if (hooks_.findStudent) {
        return hooks_.findStudent(mssv);
    }
    return studentStore_.findStudent(mssv);
}

OperationResult RegistrationSystem::evaluateEligibility(const HoSoSinhVien& sv,
                                                        const LopHocPhan& lop,
                                                        bool checkCapacity) const {
    if (hooks_.checkEligibility) {
        return hooks_.checkEligibility(sv, lop, checkCapacity);
    }
    return eligibilityChecker_.checkEligibility(sv, lop, checkCapacity);
}

bool RegistrationSystem::coursesEquivalent(const std::string& maMonA, const std::string& maMonB) {
    if (maMonA == maMonB) {
        return true;
    }
    if (hooks_.isEquivalent) {
        return hooks_.isEquivalent(maMonA, maMonB);
    }
    return equivalenceManager_.isEquivalent(maMonA, maMonB);
}

Waitlist* RegistrationSystem::getOrCreateWaitlist(LopHocPhan& lop) {
    if (lop.waitlist == nullptr) {
        lop.waitlist = new Waitlist();
    }
    return lop.waitlist;
}

void RegistrationSystem::syncOverloadForClass(const LopHocPhan& lop) {
    // Quy tắc CLOSED đã chốt: KHÔNG bao giờ đưa lớp CLOSED trở lại Heap (MC2b).
    if (lop.trangThai != ClassStatus::OPEN) {
        return;
    }

    if (lop.waitlistSize > 0) {
        if (hooks_.onOverloadUpdate) {
            hooks_.onOverloadUpdate(lop.maLop, lop.waitlistSize);
        } else {
            overloadManager_.upsertOrUpdate(lop.maLop, lop.waitlistSize);
        }
    } else {
        if (hooks_.onOverloadRemove) {
            hooks_.onOverloadRemove(lop.maLop);
        } else {
            overloadManager_.removeClass(lop.maLop);
        }
    }
}

void RegistrationSystem::notifyAvailability(const std::string& maLop) {
    if (hooks_.onAvailabilityUpdate) {
        hooks_.onAvailabilityUpdate(maLop);
    } else {
        prefixSearch_.updateAvailability(maLop);
    }
}

void RegistrationSystem::logOperation(const std::string& actionType,
                                      const std::string& relatedId,
                                      const std::string& status,
                                      const std::string& detail) {
    operationLog_.append(OperationLogEntry{actionType, relatedId, "", status, detail});
}

void RegistrationSystem::enrollStudentInClass(HoSoSinhVien& sv, LopHocPhan& lop) {
    lop.enrolledStudents.push_back(sv.mssv);
    ++lop.siSo;
    sv.lopChinhThuc.push_back(lop.maLop);
    sv.tongTinChi += lop.tinChi;
    if (hooks_.addSchedule) {
        hooks_.addSchedule(sv, lop.lichHoc);
    } else {
        scheduleBitmask_.addSchedule(sv, lop.lichHoc);
    }
}

void RegistrationSystem::cascadeRemoveFromRelatedWaitlists(HoSoSinhVien& sv,
                                                           const std::string& enrolledMaMon,
                                                           const std::string& enrolledMaLop) {
    // Sao chép danh sách mã lớp đang chờ để tránh làm hỏng iterator khi sửa sv.lopDangCho.
    const std::vector<WaitlistRegistration> pending = sv.lopDangCho;
    for (const WaitlistRegistration& reg : pending) {
        if (reg.maLop == enrolledMaLop) {
            continue;
        }
        LopHocPhan* wClass = courseStore_.findClass(reg.maLop);
        if (wClass == nullptr || wClass->waitlist == nullptr) {
            continue;
        }
        if (!coursesEquivalent(wClass->maMon, enrolledMaMon)) {
            continue;
        }
        if (!wClass->waitlist->contains(sv.mssv)) {
            continue;
        }

        // Quy tắc CLOSED đã chốt: PHẢI ghi nhật ký trước khi xóa dây chuyền.
        const bool isClosed = (wClass->trangThai == ClassStatus::CLOSED);
        logOperation("CASCADE_REMOVE_WAITLIST", wClass->maLop, "OK",
                     "Tu dong xoa " + sv.mssv + (isClosed ? " khoi hang cho CLOSED"
                                                          : " khoi hang cho OPEN") +
                         " do da co suat o " + enrolledMaLop);

        wClass->waitlist->remove(sv.mssv);
        wClass->waitlistSize = wClass->waitlist->size();
        removeWaitlistRecord(sv.lopDangCho, wClass->maLop);

        // Chỉ đồng bộ Heap MC2b nếu lớp đang OPEN; lớp CLOSED không đưa lại vào Heap.
        if (!isClosed) {
            syncOverloadForClass(*wClass);
        }
    }
}

OperationResult RegistrationSystem::registerCourse(const std::string& mssv,
                                                   const std::string& maLop) {
    LopHocPhan* lop = courseStore_.findClass(maLop);
    if (lop == nullptr) {
        logOperation("REGISTER_COURSE", maLop, "FAIL", "CLASS_NOT_FOUND: " + mssv);
        return {false, "CLASS_NOT_FOUND", "Khong tim thay lop hoc phan"};
    }

    HoSoSinhVien* sv = resolveStudent(mssv);
    if (sv == nullptr) {
        logOperation("REGISTER_COURSE", maLop, "FAIL", "STUDENT_NOT_FOUND: " + mssv);
        return {false, "STUDENT_NOT_FOUND", "Khong tim thay ho so sinh vien"};
    }

    if (lop->trangThai == ClassStatus::CLOSED) {
        logOperation("REGISTER_COURSE", maLop, "FAIL", "CLASS_CLOSED: " + mssv);
        return {false, "CLASS_CLOSED", "Lop hoc phan da dong"};
    }

    if (containsString(lop->enrolledStudents, mssv)) {
        logOperation("REGISTER_COURSE", maLop, "FAIL", "ALREADY_ENROLLED: " + mssv);
        return {false, "ALREADY_ENROLLED", "Sinh vien da dang ky chinh thuc lop nay"};
    }

    if (lop->siSo >= lop->chiTieu) {
        logOperation("REGISTER_COURSE", maLop, "FAIL", "CLASS_FULL: " + mssv);
        return {false, "CLASS_FULL", "Lop hoc phan da day"};
    }

    const OperationResult elig = evaluateEligibility(*sv, *lop, true);
    if (!elig.ok) {
        logOperation("REGISTER_COURSE", maLop, "FAIL", elig.code + ": " + mssv);
        return elig;
    }

    // Nếu sinh viên đang chờ chính lớp này thì gỡ trước khi ghi danh chính thức
    if (lop->waitlist != nullptr && lop->waitlist->contains(mssv)) {
        logOperation("CASCADE_REMOVE_WAITLIST", maLop, "OK",
                     "Go " + mssv + " khoi hang cho chinh lop " + maLop);
        lop->waitlist->remove(mssv);
        lop->waitlistSize = lop->waitlist->size();
        removeWaitlistRecord(sv->lopDangCho, maLop);
        syncOverloadForClass(*lop);
    }

    enrollStudentInClass(*sv, *lop);
    cascadeRemoveFromRelatedWaitlists(*sv, lop->maMon, lop->maLop);
    notifyAvailability(lop->maLop);
    logOperation("REGISTER_COURSE", maLop, "OK", "Dang ky thanh cong: " + mssv);
    return {true, "OK", "Dang ky chinh thuc thanh cong"};
}

OperationResult RegistrationSystem::joinWaitlist(const std::string& mssv,
                                                 const std::string& maLop,
                                                 const std::string& timestamp) {
    LopHocPhan* lop = courseStore_.findClass(maLop);
    if (lop == nullptr) {
        logOperation("JOIN_WAITLIST", maLop, "FAIL", "CLASS_NOT_FOUND: " + mssv);
        return {false, "CLASS_NOT_FOUND", "Khong tim thay lop hoc phan"};
    }

    HoSoSinhVien* sv = resolveStudent(mssv);
    if (sv == nullptr) {
        logOperation("JOIN_WAITLIST", maLop, "FAIL", "STUDENT_NOT_FOUND: " + mssv);
        return {false, "STUDENT_NOT_FOUND", "Khong tim thay ho so sinh vien"};
    }

    // Quy tắc CLOSED đã chốt: không cho vào danh sách chờ.
    if (lop->trangThai == ClassStatus::CLOSED) {
        logOperation("JOIN_WAITLIST", maLop, "FAIL", "CLASS_CLOSED: " + mssv);
        return {false, "CLASS_CLOSED", "Lop da dong, khong the vao danh sach cho"};
    }

    if (lop->siSo < lop->chiTieu) {
        logOperation("JOIN_WAITLIST", maLop, "FAIL", "SEAT_AVAILABLE: " + mssv);
        return {false, "SEAT_AVAILABLE", "Lop con cho, vui long dang ky chinh thuc"};
    }

    const OperationResult elig = evaluateEligibility(*sv, *lop, false);
    if (!elig.ok) {
        logOperation("JOIN_WAITLIST", maLop, "FAIL", elig.code + ": " + mssv);
        return elig;
    }

    Waitlist* wl = getOrCreateWaitlist(*lop);
    if (!wl->enqueue(mssv, timestamp)) {
        logOperation("JOIN_WAITLIST", maLop, "FAIL", "ALREADY_IN_WAITLIST: " + mssv);
        return {false, "ALREADY_IN_WAITLIST", "Sinh vien da nam trong danh sach cho"};
    }

    lop->waitlistSize = wl->size();
    sv->lopDangCho.push_back(WaitlistRegistration{maLop, timestamp});
    syncOverloadForClass(*lop);
    logOperation("JOIN_WAITLIST", maLop, "OK", "Vao hang cho thanh cong: " + mssv);
    return {true, "OK", "Vao danh sach cho thanh cong"};
}

OperationResult RegistrationSystem::leaveWaitlist(const std::string& mssv,
                                                  const std::string& maLop) {
    LopHocPhan* lop = courseStore_.findClass(maLop);
    if (lop == nullptr) {
        logOperation("LEAVE_WAITLIST", maLop, "FAIL", "CLASS_NOT_FOUND: " + mssv);
        return {false, "CLASS_NOT_FOUND", "Khong tim thay lop hoc phan"};
    }

    HoSoSinhVien* sv = resolveStudent(mssv);
    if (sv == nullptr) {
        logOperation("LEAVE_WAITLIST", maLop, "FAIL", "STUDENT_NOT_FOUND: " + mssv);
        return {false, "STUDENT_NOT_FOUND", "Khong tim thay ho so sinh vien"};
    }

    // Quy tắc CLOSED đã chốt: không cho rút tên thủ công.
    if (lop->trangThai == ClassStatus::CLOSED) {
        logOperation("LEAVE_WAITLIST", maLop, "FAIL", "CLASS_CLOSED_NO_MANUAL_LEAVE: " + mssv);
        return {false, "CLASS_CLOSED_NO_MANUAL_LEAVE",
                "Lop da dong, khong duoc rut ten thu cong khoi hang cho"};
    }

    if (lop->waitlist == nullptr || !lop->waitlist->remove(mssv)) {
        logOperation("LEAVE_WAITLIST", maLop, "FAIL", "NOT_IN_WAITLIST: " + mssv);
        return {false, "NOT_IN_WAITLIST", "Sinh vien khong co trong danh sach cho"};
    }

    lop->waitlistSize = lop->waitlist->size();
    removeWaitlistRecord(sv->lopDangCho, maLop);
    syncOverloadForClass(*lop);
    logOperation("LEAVE_WAITLIST", maLop, "OK", "Rut khoi hang cho thanh cong: " + mssv);
    return {true, "OK", "Rut khoi danh sach cho thanh cong"};
}

OperationResult RegistrationSystem::cancelRegistration(const std::string& mssv,
                                                        const std::string& maLop) {
    LopHocPhan* lop = courseStore_.findClass(maLop);
    if (lop == nullptr) {
        logOperation("CANCEL_REGISTRATION", maLop, "FAIL", "CLASS_NOT_FOUND: " + mssv);
        return {false, "CLASS_NOT_FOUND", "Khong tim thay lop hoc phan"};
    }

    HoSoSinhVien* sv = resolveStudent(mssv);
    if (sv == nullptr) {
        logOperation("CANCEL_REGISTRATION", maLop, "FAIL", "STUDENT_NOT_FOUND: " + mssv);
        return {false, "STUDENT_NOT_FOUND", "Khong tim thay ho so sinh vien"};
    }

    if (!containsString(lop->enrolledStudents, mssv)) {
        logOperation("CANCEL_REGISTRATION", maLop, "FAIL", "NOT_ENROLLED: " + mssv);
        return {false, "NOT_ENROLLED", "Sinh vien chua dang ky chinh thuc lop nay"};
    }

    removeString(lop->enrolledStudents, mssv);
    if (lop->siSo > 0) {
        --lop->siSo;
    }
    removeString(sv->lopChinhThuc, maLop);
    sv->tongTinChi -= lop->tinChi;
    if (sv->tongTinChi < 0) {
        sv->tongTinChi = 0;
    }
    if (hooks_.removeSchedule) {
        hooks_.removeSchedule(*sv, lop->lichHoc);
    } else {
        scheduleBitmask_.removeSchedule(*sv, lop->lichHoc);
    }

    logOperation("CANCEL_REGISTRATION", maLop, "OK", "Huy dang ky thanh cong: " + mssv);
    promoteWaitlistForClass(maLop);
    notifyAvailability(maLop);
    return {true, "OK", "Huy dang ky thanh cong"};
}

int RegistrationSystem::promoteWaitlistForClass(const std::string& maLop) {
    LopHocPhan* lop = courseStore_.findClass(maLop);
    if (lop == nullptr || lop->trangThai == ClassStatus::CLOSED || lop->waitlist == nullptr) {
        return 0;
    }

    int promoted = 0;
    while (lop->siSo < lop->chiTieu && !lop->waitlist->empty()) {
        WaitlistNode candidate;
        if (!lop->waitlist->popFront(candidate)) {
            break;
        }
        lop->waitlistSize = lop->waitlist->size();

        HoSoSinhVien* sv = resolveStudent(candidate.mssv);
        if (sv != nullptr) {
            removeWaitlistRecord(sv->lopDangCho, maLop);
        }
        if (sv == nullptr) {
            logOperation("PROMOTE_SKIP", maLop, "SKIP",
                         "STUDENT_NOT_FOUND: " + candidate.mssv);
            continue;
        }

        const OperationResult elig = evaluateEligibility(*sv, *lop, true);
        if (!elig.ok) {
            logOperation("PROMOTE_SKIP", maLop, "SKIP", elig.code + ": " + candidate.mssv);
            continue;
        }

        enrollStudentInClass(*sv, *lop);
        ++promoted;
        logOperation("PROMOTE_WAITLIST", maLop, "OK",
                     "Don FIFO thanh cong: " + candidate.mssv);
        cascadeRemoveFromRelatedWaitlists(*sv, lop->maMon, lop->maLop);
    }

    syncOverloadForClass(*lop);
    notifyAvailability(maLop);
    return promoted;
}

OperationResult RegistrationSystem::cancelClass(const std::string& maLop) {
    LopHocPhan* lop = courseStore_.findClass(maLop);
    if (lop == nullptr) {
        logOperation("CANCEL_CLASS", maLop, "FAIL", "CLASS_NOT_FOUND");
        return {false, "CLASS_NOT_FOUND", "Khong tim thay lop hoc phan"};
    }

    // Lưu thông tin cần thiết trước khi giải phóng bản ghi gốc ở bước cuối.
    const std::string maMon = lop->maMon;
    const int tinChi = lop->tinChi;
    const std::vector<KhungGioHoc> lichHoc = lop->lichHoc;
    const std::vector<std::string> enrolled = lop->enrolledStudents;

    // Bước 1: Gỡ TOÀN BỘ tham chiếu ở các chỉ mục phụ TRƯỚC (MC2a, MC2b, YC3, nhóm MaMon).
    if (hooks_.onRangeRemove) {
        hooks_.onRangeRemove(maMon, maLop);
    } else {
        rangeIndex_.remove(maMon, maLop);
    }

    if (hooks_.onOverloadRemove) {
        hooks_.onOverloadRemove(maLop);
    } else {
        overloadManager_.removeClass(maLop);
    }

    if (hooks_.onPrefixRemove) {
        hooks_.onPrefixRemove(maLop);
    } else {
        prefixSearch_.remove(maLop);
    }

    if (hooks_.onGroupRemove) {
        hooks_.onGroupRemove(maMon, maLop);
    } else {
        groupIndex_.removeClass(maMon, maLop);
    }

    // Bước 2: Dọn Waitlist và gỡ mã lớp khỏi lopDangCho của từng sinh viên đang chờ.
    if (lop->waitlist != nullptr) {
        const std::vector<WaitlistNode> waiting = lop->waitlist->getWaitingStudents();
        for (const WaitlistNode& node : waiting) {
            HoSoSinhVien* sv = resolveStudent(node.mssv);
            if (sv != nullptr) {
                removeWaitlistRecord(sv->lopDangCho, maLop);
            }
        }
        delete lop->waitlist;
        lop->waitlist = nullptr;
        lop->waitlistSize = 0;
    }

    // Bước 3: Dọn hồ sơ sinh viên đăng ký chính thức (liên kết 2 chiều, KHÔNG quét toàn bộ SV).
    for (const std::string& mssv : enrolled) {
        HoSoSinhVien* sv = resolveStudent(mssv);
        if (sv == nullptr) {
            continue;
        }
        removeString(sv->lopChinhThuc, maLop);
        sv->tongTinChi -= tinChi;
        if (sv->tongTinChi < 0) {
            sv->tongTinChi = 0;
        }
        if (hooks_.removeSchedule) {
            hooks_.removeSchedule(*sv, lichHoc);
        } else {
            scheduleBitmask_.removeSchedule(*sv, lichHoc);
        }
    }

    // Bước 4: CourseStore giải phóng bản ghi LopHocPhan gốc sau cùng.
    courseStore_.removeClass(maLop);
    logOperation("CANCEL_CLASS", maLop, "OK", "Huy lop va don sach tham chieu thanh cong");
    return {true, "OK", "Huy lop thanh cong"};
}

}  // namespace dsa
