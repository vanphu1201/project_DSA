#pragma once

// Owner: Trần Văn Phú (PHU-06 — Giao diện bộ điều phối Core dùng chung)
// Các thành viên triển khai nhóm hàm thuộc phạm vi của mình trong các tệp .cpp tương ứng:
// - Phú:   src/core/coordinator/Registration.cpp
// - Tường: src/core/coordinator/CourseAdministration.cpp
// - Đồng:  src/core/coordinator/CapacityManagement.cpp

#include "core/models/Types.h"
#include "core/modules/AlternativeSuggestion.h"
#include "core/modules/CourseGroupIndex.h"
#include "core/modules/CourseLookup.h"
#include "core/modules/CourseRangeIndex.h"
#include "core/modules/EligibilityChecker.h"
#include "core/modules/EquivalenceManager.h"
#include "core/modules/OperationLog.h"
#include "core/modules/OverloadManager.h"
#include "core/modules/PrefixSearch.h"
#include "core/modules/ScheduleBitmask.h"
#include "core/modules/Waitlist.h"
#include "core/repositories/CourseStore.h"
#include "core/repositories/CurriculumStore.h"
#include "core/repositories/StudentStore.h"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace dsa {

// Callback tùy chọn phục vụ kiểm thử độc lập (mock) trước khi các module liên quan hoàn thiện.
// Khi để trống, RegistrationSystem sẽ gọi trực tiếp vào các module thật của từng thành viên.
struct CoreHooks {
    std::function<HoSoSinhVien*(const std::string&)> findStudent;
    std::function<OperationResult(const HoSoSinhVien&, const LopHocPhan&, bool)> checkEligibility;
    std::function<bool(HoSoSinhVien&, const std::vector<KhungGioHoc>&)> addSchedule;
    std::function<bool(HoSoSinhVien&, const std::vector<KhungGioHoc>&)> removeSchedule;
    std::function<bool(const std::string&, const std::string&)> isEquivalent;
    std::function<void(const std::string&, std::size_t)> onOverloadUpdate;
    std::function<bool(const std::string&)> onOverloadRemove;
    std::function<void(const std::string&)> onAvailabilityUpdate;
    std::function<bool(const std::string&, const std::string&)> onRangeRemove;
    std::function<bool(const std::string&, const std::string&)> onGroupRemove;
    std::function<bool(const std::string&)> onPrefixRemove;
};

class RegistrationSystem {
public:
    RegistrationSystem();
    ~RegistrationSystem();

    RegistrationSystem(const RegistrationSystem&) = delete;
    RegistrationSystem& operator=(const RegistrationSystem&) = delete;

    // --- Nhóm hàm đăng ký & hủy lớp: Trần Văn Phú (Registration.cpp) ---
    OperationResult registerCourse(const std::string& mssv, const std::string& maLop);
    OperationResult joinWaitlist(const std::string& mssv,
                                 const std::string& maLop,
                                 const std::string& timestamp);
    OperationResult leaveWaitlist(const std::string& mssv, const std::string& maLop);
    OperationResult cancelRegistration(const std::string& mssv, const std::string& maLop);
    int promoteWaitlistForClass(const std::string& maLop);
    OperationResult cancelClass(const std::string& maLop);

    // --- Nhóm hàm mở & cập nhật lớp: Cao Chí Tường (CourseAdministration.cpp) ---
    OperationResult openClass(const LopHocPhan& lop);
    OperationResult updateClass(const LopHocPhan& lop);

    // --- Nhóm hàm điều tiết chỉ tiêu & xác nhận gợi ý: Nguyễn Xuân Đồng (CapacityManagement.cpp) ---
    OperationResult closeClass(const std::string& maLop);
    OperationResult increaseCapacity(const std::string& maLop, int newCapacity);
    OperationResult confirmAlternativeRegistration(const std::string& mssv,
                                                     const std::string& maLopThayThe);

    // --- Tích hợp Persistence / Bulk Load & Gợi ý thay thế ---
    OperationResult loadFromDirectory(const std::string& inputDir);
    OperationResult saveToDirectory(const std::string& outputDir) const;
    std::vector<LopHocPhan*> suggestAlternatives(const std::string& mssv,
                                                 const std::string& maLopHienTai);

    // Truy cập kho dữ liệu gốc, nhật ký và cấu hình hook kiểm thử
    CourseStore& courseStore();
    const CourseStore& courseStore() const;
    const StudentStore& studentStore() const;
    const CurriculumStore& curriculumStore() const;
    const CourseRangeIndex& rangeIndex() const;
    const PrefixSearch& prefixSearch() const;
    const EligibilityChecker& eligibilityChecker() const;
    EquivalenceManager& equivalenceManager();
    const OverloadManager& overloadManager() const;
    OperationLog& operationLog();
    const OperationLog& operationLog() const;
    void setHooks(CoreHooks hooks);

private:
    HoSoSinhVien* resolveStudent(const std::string& mssv);
    OperationResult evaluateEligibility(const HoSoSinhVien& sv,
                                        const LopHocPhan& lop,
                                        bool checkCapacity) const;
    bool coursesEquivalent(const std::string& maMonA, const std::string& maMonB);
    Waitlist* getOrCreateWaitlist(LopHocPhan& lop);
    void syncOverloadForClass(const LopHocPhan& lop);
    void notifyAvailability(const std::string& maLop);
    void cascadeRemoveFromRelatedWaitlists(HoSoSinhVien& sv,
                                           const std::string& enrolledMaMon,
                                           const std::string& enrolledMaLop);
    void enrollStudentInClass(HoSoSinhVien& sv, LopHocPhan& lop);
    void logOperation(const std::string& actionType,
                      const std::string& relatedId,
                      const std::string& status,
                      const std::string& detail);

    CourseStore courseStore_;
    StudentStore studentStore_;
    CurriculumStore curriculumStore_;
    CourseLookup courseLookup_;
    CourseRangeIndex rangeIndex_;
    CourseGroupIndex groupIndex_;
    EligibilityChecker eligibilityChecker_;
    ScheduleBitmask scheduleBitmask_;
    OverloadManager overloadManager_;
    AlternativeSuggestion alternativeSuggestion_;
    PrefixSearch prefixSearch_;
    EquivalenceManager equivalenceManager_;
    OperationLog operationLog_;
    CoreHooks hooks_;
};

}  // namespace dsa
