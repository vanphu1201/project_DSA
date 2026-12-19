#include "core/coordinator/BulkLoader.h"

#include "core/modules/CourseGroupIndex.h"
#include "core/modules/CourseRangeIndex.h"
#include "core/modules/EquivalenceManager.h"
#include "core/modules/OperationLog.h"
#include "core/modules/OverloadManager.h"
#include "core/modules/PrefixSearch.h"
#include "core/modules/Waitlist.h"
#include "core/repositories/CourseStore.h"
#include "core/repositories/CurriculumStore.h"
#include "core/repositories/StudentStore.h"
#include "persistence/JsonLoader.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// Owner: Trần Gia Huy (HUY-05)

namespace dsa {
    namespace {

        struct PendingWaitlistEntry {
            std::string mssv;
            std::string thoiDiemGhiDanh;
        };

        struct StagedStudentWaitlist {
            std::string mssv;
            std::vector<WaitlistRegistration> entries;
        };

        bool hasAnyTarget(const BulkLoadTargets& targets) {
            return targets.courseStore != nullptr ||
                targets.studentStore != nullptr ||
                targets.curriculumStore != nullptr ||
                targets.rangeIndex != nullptr ||
                targets.groupIndex != nullptr ||
                targets.prefixSearch != nullptr ||
                targets.overloadManager != nullptr ||
                targets.equivalenceManager != nullptr ||
                targets.operationLog != nullptr;
        }

        void cleanupExistingTargets(const BulkLoadTargets& targets) {
            // Gỡ khỏi các chỉ mục tham chiếu trước khi CourseStore giải phóng LopHocPhan*.
            // Đặc biệt cần thiết vì PrefixSearch và OverloadManager hiện chưa có hàm clear().
            if (targets.courseStore != nullptr) {
                targets.courseStore->forEach([&](const std::string&, LopHocPhan* lop) {
                    if (lop == nullptr) {
                        return;
                    }
                    if (targets.prefixSearch != nullptr) {
                        targets.prefixSearch->remove(lop->maLop);
                    }
                    if (targets.overloadManager != nullptr) {
                        targets.overloadManager->removeClass(lop->maLop);
                    }
                    if (targets.rangeIndex != nullptr) {
                        targets.rangeIndex->remove(lop->maMon, lop->maLop);
                    }
                    if (targets.groupIndex != nullptr) {
                        targets.groupIndex->removeClass(lop->maMon, lop->maLop);
                    }
                    });
            }

            if (targets.rangeIndex != nullptr) {
                targets.rangeIndex->clear();
            }
            if (targets.groupIndex != nullptr) {
                targets.groupIndex->clear();
            }
            if (targets.courseStore != nullptr) {
                targets.courseStore->clear();
            }
            if (targets.studentStore != nullptr) {
                targets.studentStore->clear();
            }
            if (targets.curriculumStore != nullptr) {
                targets.curriculumStore->clear();
            }
            if (targets.equivalenceManager != nullptr) {
                targets.equivalenceManager->clear();
            }
        }

        void addUniqueCourseCode(const std::string& rawCode,
            std::unordered_set<std::string>& seen,
            std::vector<std::string>& outCourses) {
            const std::string normalized = EquivalenceManager::normalizeCode(rawCode);
            if (normalized.empty()) {
                return;
            }
            if (seen.insert(normalized).second) {
                outCourses.push_back(normalized);
            }
        }

        // Helper dự phòng khi caller chưa truyền callback ScheduleBitmask::addSchedule thật.
        // Quy ước lịch Việt Nam: thứ 2..8 -> chỉ số 0..6 (riêng 1 -> 6), tiết 1..16 -> bit 0..15.
        // Trả false nếu khung giờ không hợp lệ hoặc bị trùng tiết (nhưng vẫn bật bit để phản ánh dữ liệu nạp).
        bool applyFallbackSchedule(HoSoSinhVien& sv, const std::vector<KhungGioHoc>& slots) {
            bool allClean = true;
            for (const KhungGioHoc& slot : slots) {
                int dayIdx = -1;
                if (slot.thu >= 2 && slot.thu <= 8) {
                    dayIdx = slot.thu - 2;
                }
                else if (slot.thu == 1) {
                    dayIdx = 6;
                }

                if (dayIdx < 0 || dayIdx >= 7 ||
                    slot.tietBatDau < 1 || slot.tietKetThuc > 16 ||
                    slot.tietKetThuc < slot.tietBatDau) {
                    allClean = false;
                    continue;
                }

                std::uint16_t mask = 0;
                for (int period = slot.tietBatDau; period <= slot.tietKetThuc; ++period) {
                    mask = static_cast<std::uint16_t>(mask | (1u << (period - 1)));
                }

                const std::size_t idx = static_cast<std::size_t>(dayIdx);
                if ((sv.tkb[idx] & mask) != 0) {
                    allClean = false;
                }
                sv.tkb[idx] = static_cast<std::uint16_t>(sv.tkb[idx] | mask);
            }
            return allClean;
        }

        bool coursesMatchOrEquivalent(const std::string& courseA,
            const std::string& courseB,
            EquivalenceManager* eqMgr) {
            const std::string normA = EquivalenceManager::normalizeCode(courseA);
            const std::string normB = EquivalenceManager::normalizeCode(courseB);
            if (normA.empty() || normB.empty()) {
                return false;
            }
            if (normA == normB) {
                return true;
            }
            if (eqMgr != nullptr) {
                return eqMgr->isEquivalent(normA, normB);
            }
            return false;
        }

        bool findWaitlistCourseConflict(const HoSoSinhVien& sv,
            const std::string& targetMaMon,
            CourseStore* courseStore,
            EquivalenceManager* eqMgr,
            std::string& outReason) {
            for (const std::string& passed : sv.monDaDat) {
                if (coursesMatchOrEquivalent(passed, targetMaMon, eqMgr)) {
                    outReason = "already passed course " + passed;
                    return true;
                }
            }
            if (courseStore != nullptr) {
                for (const std::string& enrolledMaLop : sv.lopChinhThuc) {
                    const LopHocPhan* enrolledCls = courseStore->findClass(enrolledMaLop);
                    if (enrolledCls != nullptr &&
                        coursesMatchOrEquivalent(enrolledCls->maMon, targetMaMon, eqMgr)) {
                        outReason = "already enrolled in " + enrolledMaLop + " (" + enrolledCls->maMon + ")";
                        return true;
                    }
                }
            }
            return false;
        }

    }  // namespace

    OperationResult BulkLoader::loadFromDirectory(const std::string& inputDir) {
        (void)inputDir;
        return { false, "NO_TARGETS",
                "Call loadFromDirectory(inputDir, targets, outReport, options) with Core module pointers." };
    }

    OperationResult BulkLoader::loadFromDirectory(const std::string& inputDir,
        const BulkLoadTargets& targets,
        BulkLoadReport* outReport,
        const BulkLoadOptions& options) {
        if (!hasAnyTarget(targets)) {
            return { false, "NO_TARGETS", "At least one target module pointer must be non-null." };
        }

        // Đọc & xác thực 4 tệp JSON trước; nếu lỗi thì giữ nguyên dữ liệu cũ trong RAM.
        JsonLoader jsonLoader;
        LoadedDataset dataset;
        const OperationResult loadRes = jsonLoader.loadInputDirectory(inputDir, dataset);
        if (!loadRes.ok) {
            return loadRes;
        }

        cleanupExistingTargets(targets);

        BulkLoadReport localReport;
        BulkLoadReport& report = (outReport != nullptr) ? *outReport : localReport;
        report = BulkLoadReport{};

        // =========================================================================
        // BƯỚC 1: Ước lượng quy mô, gom tập MaMon hợp lệ và reserve các bảng băm
        // (Vùng đệm staging cục bộ chỉ tồn tại trong lúc nạp, không giữ lại trong Core)
        // =========================================================================
        std::unordered_set<std::string> seenCourses;
        std::vector<std::string> validCourses;
        seenCourses.reserve(dataset.curricula.size() * 8 + dataset.classes.size() + 16);

        for (const CurriculumRecord& rec : dataset.curricula) {
            for (const std::string& maMon : rec.maMonList) {
                addUniqueCourseCode(maMon, seenCourses, validCourses);
            }
        }
        for (const LopHocPhan& cls : dataset.classes) {
            addUniqueCourseCode(cls.maMon, seenCourses, validCourses);
        }
        for (const HoSoSinhVien& sv : dataset.students) {
            for (const std::string& passed : sv.monDaDat) {
                addUniqueCourseCode(passed, seenCourses, validCourses);
            }
        }
        // TUYỆT ĐỐI không gom MaMon từ dataset.equivalences theo đúng quy tắc YC5 / D3.

        report.validCourseCount = validCourses.size();

        if (targets.curriculumStore != nullptr) {
            targets.curriculumStore->reserve(dataset.curricula.size());
        }
        if (targets.courseStore != nullptr) {
            targets.courseStore->reserve(dataset.classes.size());
        }
        if (targets.groupIndex != nullptr) {
            targets.groupIndex->reserve(validCourses.size());
        }
        if (targets.studentStore != nullptr) {
            targets.studentStore->reserve(dataset.students.size());
        }

        // =========================================================================
        // BƯỚC 2: Nạp CTĐT và dựng nhóm học phần tương đương (EquivalenceManager)
        // =========================================================================
        if (targets.curriculumStore != nullptr) {
            for (const CurriculumRecord& rec : dataset.curricula) {
                if (targets.curriculumStore->setCurriculum(rec.maNganh, rec.maMonList)) {
                    ++report.curriculumCount;
                }
            }
        }

        if (targets.equivalenceManager != nullptr) {
            const BuildGroupsResult eqRes =
                targets.equivalenceManager->buildGroups(validCourses, dataset.equivalences);
            report.appliedEquivalenceRules = eqRes.appliedRuleCount;
            report.skippedInvalidEquivalenceRules = eqRes.skippedInvalidCount;
            report.skippedDuplicateEquivalenceRules = eqRes.skippedDuplicateCount;
            for (const std::string& warning : eqRes.warnings) {
                report.warnings.push_back(warning);
            }
        }

        // =========================================================================
        // BƯỚC 3: Nạp N lớp vào CourseStore (MC1) và gắn con trỏ sang MC2a / Group / Trie
        // (Đặt siSo = 0 trước để Bước 4 tính lại chính xác rồi mới đồng bộ khả dụng Trie)
        // =========================================================================
        std::unordered_set<std::string> seenClasses;
        seenClasses.reserve(dataset.classes.size() + 16);
        std::unordered_map<std::string, int> declaredSiSoByClass;
        declaredSiSoByClass.reserve(dataset.classes.size() + 16);
        std::vector<LopHocPhan*> insertedClasses;
        insertedClasses.reserve(dataset.classes.size());

        if (targets.courseStore != nullptr) {
            for (LopHocPhan cls : dataset.classes) {
                if (!seenClasses.insert(cls.maLop).second) {
                    report.warnings.push_back("Duplicate class code skipped: " + cls.maLop);
                    continue;
                }
                const int declaredSiSo = cls.siSo;
                cls.siSo = 0;
                cls.waitlistSize = 0;
                cls.waitlist = nullptr;
                cls.enrolledStudents.clear();

                LopHocPhan* stored = targets.courseStore->insertClass(cls);
                if (stored == nullptr) {
                    report.warnings.push_back("CourseStore rejected class: " + cls.maLop);
                    continue;
                }

                declaredSiSoByClass[stored->maLop] = declaredSiSo;
                insertedClasses.push_back(stored);

                if (targets.rangeIndex != nullptr) {
                    targets.rangeIndex->insert(stored);
                }
                if (targets.groupIndex != nullptr) {
                    targets.groupIndex->addClass(stored);
                }
                if (targets.prefixSearch != nullptr) {
                    targets.prefixSearch->insert(stored);
                }
            }
            report.classCount = insertedClasses.size();
        }

        // =========================================================================
        // BƯỚC 4: Nạp hồ sơ sinh viên, đồng bộ siSo/tongTinChi/tkb[7] và khả dụng Trie
        // =========================================================================
        std::unordered_set<std::string> seenStudents;
        seenStudents.reserve(dataset.students.size() + 16);
        std::vector<StagedStudentWaitlist> stagedWaitlists;
        stagedWaitlists.reserve(dataset.students.size());

        if (targets.studentStore != nullptr) {
            for (HoSoSinhVien sv : dataset.students) {
                if (!seenStudents.insert(sv.mssv).second) {
                    report.warnings.push_back("Duplicate student MSSV skipped: " + sv.mssv);
                    continue;
                }

                std::vector<WaitlistRegistration> rawWait = std::move(sv.lopDangCho);
                sv.lopDangCho.clear();
                sv.tongTinChi = 0;
                sv.tkb.fill(0);

                std::vector<std::string> cleanEnrolled;
                cleanEnrolled.reserve(sv.lopChinhThuc.size());
                std::unordered_set<std::string> seenEnrolledForStudent;

                for (const std::string& maLop : sv.lopChinhThuc) {
                    if (!seenEnrolledForStudent.insert(maLop).second) {
                        report.warnings.push_back("Student " + sv.mssv +
                            " has duplicate enrolled class " + maLop);
                        continue;
                    }

                    if (targets.courseStore != nullptr) {
                        LopHocPhan* cls = targets.courseStore->findClass(maLop);
                        if (cls == nullptr) {
                            report.warnings.push_back("Student " + sv.mssv +
                                " references unknown enrolled class " + maLop);
                            continue;
                        }

                        cls->siSo += 1;
                        cls->enrolledStudents.push_back(sv.mssv);
                        sv.tongTinChi += cls->tinChi;

                        const bool schedOk = targets.addSchedule
                            ? targets.addSchedule(sv, cls->lichHoc)
                            : applyFallbackSchedule(sv, cls->lichHoc);
                        if (!schedOk) {
                            report.warnings.push_back("Schedule conflict or invalid slot for student " +
                                sv.mssv + " in class " + maLop);
                        }
                    }
                    cleanEnrolled.push_back(maLop);
                }

                sv.lopChinhThuc = std::move(cleanEnrolled);
                if (!targets.studentStore->upsertStudent(sv)) {
                    report.warnings.push_back("StudentStore rejected student: " + sv.mssv);
                    continue;
                }

                ++report.studentCount;
                if (!rawWait.empty()) {
                    report.rawWaitlistCount += rawWait.size();
                    stagedWaitlists.push_back({ sv.mssv, std::move(rawWait) });
                }
            }
        }

        // Đối chiếu sĩ số khai báo vs thực tế và cập nhật bộ đếm khả dụng của Trie.
        for (LopHocPhan* cls : insertedClasses) {
            const auto it = declaredSiSoByClass.find(cls->maLop);
            if (it != declaredSiSoByClass.end() && it->second != cls->siSo) {
                report.warnings.push_back("Class " + cls->maLop + ": declared siSo=" +
                    std::to_string(it->second) +
                    " differs from actual enrolled count=" +
                    std::to_string(cls->siSo));
            }
            if (cls->siSo > cls->chiTieu) {
                report.warnings.push_back("Class " + cls->maLop + ": enrolled count (" +
                    std::to_string(cls->siSo) + ") exceeds chiTieu (" +
                    std::to_string(cls->chiTieu) + ")");
            }
            if (targets.prefixSearch != nullptr) {
                targets.prefixSearch->updateAvailability(cls->maLop);
            }
        }

        // =========================================================================
        // BƯỚC 5: Gom & sắp FIFO lượt chờ, dựng Waitlist, cuối cùng nạp OverloadManager
        // =========================================================================
        std::unordered_map<std::string, std::vector<PendingWaitlistEntry>> waitlistByClass;
        waitlistByClass.reserve(insertedClasses.size() + 16);

        if (targets.courseStore != nullptr && targets.studentStore != nullptr) {
            for (const StagedStudentWaitlist& staged : stagedWaitlists) {
                const HoSoSinhVien* sv = targets.studentStore->findStudent(staged.mssv);
                if (sv == nullptr) {
                    continue;
                }
                for (const WaitlistRegistration& wr : staged.entries) {
                    LopHocPhan* cls = targets.courseStore->findClass(wr.maLop);
                    if (cls == nullptr) {
                        report.warnings.push_back("Student " + staged.mssv +
                            " references unknown waitlist class " + wr.maLop);
                        continue;
                    }

                    std::string conflictReason;
                    if (findWaitlistCourseConflict(*sv, cls->maMon, targets.courseStore,
                        targets.equivalenceManager, conflictReason)) {
                        report.warnings.push_back("Student " + staged.mssv + " waiting for " +
                            wr.maLop + " (" + cls->maMon + ") while " +
                            conflictReason);
                        if (options.dropConflictingWaitlist) {
                            continue;
                        }
                    }

                    waitlistByClass[wr.maLop].push_back({ staged.mssv, wr.thoiDiemGhiDanh });
                }
            }

            for (auto& kv : waitlistByClass) {
                const std::string& maLop = kv.first;
                std::vector<PendingWaitlistEntry>& entries = kv.second;
                LopHocPhan* cls = targets.courseStore->findClass(maLop);
                if (cls == nullptr) {
                    continue;
                }

                // Đồng hạng thoiDiemGhiDanh thì xét MSSV tăng dần theo quy ước D3.
                std::sort(entries.begin(), entries.end(),
                    [](const PendingWaitlistEntry& a, const PendingWaitlistEntry& b) {
                        if (a.thoiDiemGhiDanh != b.thoiDiemGhiDanh) {
                            return a.thoiDiemGhiDanh < b.thoiDiemGhiDanh;
                        }
                        return a.mssv < b.mssv;
                    });

                Waitlist* wl = cls->waitlist;
                if (wl == nullptr) {
                    wl = targets.ensureWaitlist
                        ? targets.ensureWaitlist(*cls)
                        : new Waitlist();
                    cls->waitlist = wl;
                }
                else {
                    wl->clear();
                }

                for (const PendingWaitlistEntry& entry : entries) {
                    if (wl->contains(entry.mssv)) {
                        report.warnings.push_back("Duplicate waitlist entry skipped for student " +
                            entry.mssv + " in class " + maLop);
                        continue;
                    }
                    if (wl->enqueue(entry.mssv, entry.thoiDiemGhiDanh)) {
                        HoSoSinhVien* sv = targets.studentStore->findStudent(entry.mssv);
                        if (sv != nullptr) {
                            sv->lopDangCho.push_back({ maLop, entry.thoiDiemGhiDanh });
                        }
                        ++report.enqueuedWaitlistCount;
                    }
                }
                cls->waitlistSize = wl->size();
            }
        }

        // TODO(DON-01/MC2b): Khi OverloadManager bổ sung hàm buildHeap(...) (Floyd O(M)),
        // chuyển vòng dưới sang gom danh sách lớp OPEN có waitlistSize >= 1 rồi buildHeap một lần.
        if (targets.overloadManager != nullptr) {
            for (LopHocPhan* cls : insertedClasses) {
                if (cls->trangThai == ClassStatus::OPEN && cls->waitlistSize >= 1) {
                    targets.overloadManager->upsertOrUpdate(cls->maLop, cls->waitlistSize);
                    ++report.overloadedClassCount;
                }
            }
        }

        if (targets.operationLog != nullptr) {
            targets.operationLog->append({
                "BULK_LOAD",
                inputDir,
                "",
                "OK",
                "Loaded curricula=" + std::to_string(report.curriculumCount) +
                    ", classes=" + std::to_string(report.classCount) +
                    ", students=" + std::to_string(report.studentCount) +
                    ", waitlist=" + std::to_string(report.enqueuedWaitlistCount) +
                    ", overloaded=" + std::to_string(report.overloadedClassCount) +
                    ", warnings=" + std::to_string(report.warnings.size())
                });
        }

        return { true, "OK", "Bulk load completed with " +
                                std::to_string(report.warnings.size()) + " warning(s)." };
    }

}  // namespace dsa