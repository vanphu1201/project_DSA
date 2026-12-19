#include "core/coordinator/RegistrationSystem.h"

// Owner: Nguyễn Xuân Đồng (DON-04, DON-05)

namespace dsa {

OperationResult RegistrationSystem::closeClass(const std::string& maLop) {
    if (maLop.empty()) {
        logOperation("CLOSE_CLASS", maLop, "FAIL", "Mã lớp rỗng");
        return {false, "INVALID_ARGUMENT", "Mã lớp không được rỗng"};
    }

    LopHocPhan* lop = courseLookup_.findClass(maLop);
    if (lop == nullptr) {
        logOperation("CLOSE_CLASS", maLop, "fail", "Không tìm thấy lớp học phần");
        return {false, "CLASS_NOT_FOUND", "Không tìm thấy lớp học phần: " + maLop};
    }

    if (lop->trangThai == ClassStatus::CLOSED) {
        logOperation("CLOSE_CLASS", maLop, "fail", "Lớp đã ở trạng thái CLOSED");
        return {false, "ALREADY_CLOSED", "Lớp học phần đã ở trạng thái CLOSED: " + maLop};
    }

    lop->trangThai = ClassStatus::CLOSED;

    // Gỡ khỏi Heap MC2b; tuyệt đối giữ nguyên waitlist và waitlistSize theo quy tắc CLOSED.
    if (hooks_.onOverloadRemove) {
        hooks_.onOverloadRemove(maLop);
    } else {
        overloadManager_.removeClass(maLop);
    }

    // Cập nhật bộ đếm lớp OPEN còn chỗ trên Trie (YC3).
    notifyAvailability(maLop);

    logOperation("CLOSE_CLASS", maLop, "OK",
                 "Đã chuyển CLOSED, gỡ MC2b, cập nhật YC3; giữ nguyên danh sách chờ");
    return {true, "OK", "Đã đóng lớp học phần: " + maLop};
}

OperationResult RegistrationSystem::increaseCapacity(const std::string& maLop, int newCapacity) {
    if (maLop.empty()) {
        logOperation("INCREASE_CAPACITY", maLop, "fail", "Mã lớp rỗng");
        return {false, "INVALID_ARGUMENT", "Mã lớp không được rỗng"};
    }

    if (newCapacity <= 0) {
        logOperation("INCREASE_CAPACITY", maLop, "fail",
                     "Chỉ tiêu mới không hợp lệ: " + std::to_string(newCapacity));
        return {false, "INVALID_CAPACITY", "Chỉ tiêu mới phải lớn hơn 0"};
    }

    LopHocPhan* lop = courseLookup_.findClass(maLop);
    if (lop == nullptr) {
        logOperation("INCREASE_CAPACITY", maLop, "fail", "Không tìm thấy lớp học phần");
        return {false, "CLASS_NOT_FOUND", "Không tìm thấy lớp học phần: " + maLop};
    }

    const int oldCapacity = lop->chiTieu;
    if (newCapacity <= oldCapacity) {
        logOperation("INCREASE_CAPACITY", maLop, "fail",
                     "Chỉ tiêu mới (" + std::to_string(newCapacity) +
                         ") phải lớn hơn chỉ tiêu hiện tại (" + std::to_string(oldCapacity) + ")");
        return {false, "INVALID_CAPACITY", "Chỉ tiêu mới phải lớn hơn chỉ tiêu hiện tại"};
    }

    lop->chiTieu = newCapacity;

    // Theo quy tắc CLOSED: không xét đôn và không đưa lớp CLOSED quay lại Heap MC2b.
    if (lop->trangThai == ClassStatus::CLOSED) {
        if (hooks_.onOverloadRemove) {
            hooks_.onOverloadRemove(maLop);
        } else {
            overloadManager_.removeClass(maLop);
        }
        notifyAvailability(maLop);

        logOperation("INCREASE_CAPACITY", maLop, "OK",
                     "Tăng chỉ tiêu lớp CLOSED từ " + std::to_string(oldCapacity) +
                         " lên " + std::to_string(newCapacity) + "; không xét đôn");
        return {true, "OK",
                "Đã tăng chỉ tiêu lớp CLOSED " + maLop + " lên " + std::to_string(newCapacity) +
                    " (không xét đôn)"};
    }

    // Gọi luồng xét đôn FIFO của Phú (tự tái kiểm tra YC2 và xóa dây chuyền).
    const int promotedCount = promoteWaitlistForClass(maLop);

    // Đồng bộ lại MC2b (waitlistSize == 0 sẽ tự bị loại khỏi Heap) và YC3.
    const bool hadWaitlist = (lop->waitlist != nullptr);
    if (!hadWaitlist) {
        syncOverloadForClass(*lop);
        notifyAvailability(maLop);
    }

    logOperation("INCREASE_CAPACITY", maLop, "OK",
                 "Tăng chỉ tiêu từ " + std::to_string(oldCapacity) +
                     " lên " + std::to_string(newCapacity) +
                     ", đã xét đôn " + std::to_string(promotedCount) + " sinh viên");
    return {true, "OK",
            "Đã tăng chỉ tiêu lớp " + maLop + " lên " + std::to_string(newCapacity) +
                ", đã đôn " + std::to_string(promotedCount) + " sinh viên"};
}

OperationResult RegistrationSystem::confirmAlternativeRegistration(
    const std::string& mssv,
    const std::string& maLopThayThe) {
    if (mssv.empty() || maLopThayThe.empty()) {
        logOperation("CONFIRM_ALTERNATIVE", maLopThayThe, "fail",
                     "MSSV hoặc mã lớp thay thế rỗng");
        return {false, "INVALID_ARGUMENT", "MSSV và mã lớp thay thế không được rỗng"};
    }

    HoSoSinhVien* sv = resolveStudent(mssv);
    if (sv == nullptr) {
        logOperation("CONFIRM_ALTERNATIVE", maLopThayThe, "fail",
                     "Không tìm thấy sinh viên: " + mssv);
        return {false, "STUDENT_NOT_FOUND", "Không tìm thấy sinh viên: " + mssv};
    }

    LopHocPhan* target = courseLookup_.findClass(maLopThayThe);
    if (target == nullptr) {
        logOperation("CONFIRM_ALTERNATIVE", maLopThayThe, "fail",
                     "Không tìm thấy lớp thay thế");
        return {false, "CLASS_NOT_FOUND", "Không tìm thấy lớp thay thế: " + maLopThayThe};
    }

    if (target->trangThai != ClassStatus::OPEN) {
        logOperation("CONFIRM_ALTERNATIVE", maLopThayThe, "fail",
                     mssv + ": lớp thay thế đã CLOSED");
        return {false, "CLASS_CLOSED", "Lớp thay thế đã đóng: " + maLopThayThe};
    }

    if (target->siSo >= target->chiTieu) {
        logOperation("CONFIRM_ALTERNATIVE", maLopThayThe, "fail",
                     mssv + ": lớp thay thế đã hết chỗ");
        return {false, "CLASS_FULL", "Lớp thay thế đã hết chỗ: " + maLopThayThe};
    }

    // Ràng buộc D2: sinh viên phải đang chờ ở một lớp khác cùng MaMon.
    bool hasMatchingWaitlist = false;
    for (const auto& reg : sv->lopDangCho) {
        if (reg.maLop == maLopThayThe) {
            continue;
        }
        const LopHocPhan* waitingClass = courseLookup_.findClass(reg.maLop);
        if (waitingClass != nullptr && waitingClass->maMon == target->maMon) {
            hasMatchingWaitlist = true;
            break;
        }
    }
    if (!hasMatchingWaitlist) {
        logOperation("CONFIRM_ALTERNATIVE", maLopThayThe, "fail",
                     mssv + ": không có lớp chờ cùng mã môn " + target->maMon);
        return {false, "INVALID_ALTERNATIVE",
                "Sinh viên không có lớp đang chờ cùng mã môn " + target->maMon};
    }

    // Tái kiểm tra điều kiện tại thời điểm chốt qua YC2 (kèm checkCapacity = true).
    const OperationResult eligibility = evaluateEligibility(*sv, *target, true);
    if (!eligibility.ok) {
        logOperation("CONFIRM_ALTERNATIVE", maLopThayThe, "fail",
                     mssv + ": " + eligibility.code);
        return eligibility;
    }

    // Ủy quyền toàn bộ việc cập nhật MC1/hồ sơ/YC1 (xóa dây chuyền)/MC2b/YC3 cho luồng chung.
    const OperationResult regResult = registerCourse(mssv, maLopThayThe);
    logOperation("CONFIRM_ALTERNATIVE", maLopThayThe, regResult.ok ? "OK" : "fail",
                 mssv + ": " + regResult.code);
    return regResult;
}

}  // namespace dsa