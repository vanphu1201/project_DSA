#pragma once

// Owner: Trần Văn Phú (PHU-06 — Giao diện bộ điều phối Core dùng chung)
// Các thành viên triển khai nhóm hàm thuộc phạm vi của mình trong các tệp .cpp tương ứng:
// - Phú:   src/core/coordinator/Registration.cpp
// - Tường: src/core/coordinator/CourseAdministration.cpp
// - Đồng:  src/core/coordinator/CapacityManagement.cpp

#include "core/models/Types.hpp"
#include "core/modules/AlternativeSuggestion.hpp"
#include "core/modules/CourseGroupIndex.hpp"
#include "core/modules/CourseLookup.hpp"
#include "core/modules/CourseRangeIndex.hpp"
#include "core/modules/EligibilityChecker.hpp"
#include "core/modules/EquivalenceManager.hpp"
#include "core/modules/OperationLog.hpp"
#include "core/modules/OverloadManager.hpp"
#include "core/modules/PrefixSearch.hpp"
#include "core/modules/ScheduleBitmask.hpp"
#include "core/repositories/CourseStore.hpp"
#include "core/repositories/CurriculumStore.hpp"
#include "core/repositories/StudentStore.hpp"

#include <string>

namespace dsa {

class RegistrationSystem {
public:
    RegistrationSystem() = default;
    ~RegistrationSystem() = default;

    // --- Nhóm hàm đăng ký & hủy lớp: Trần Văn Phú (Registration.cpp) ---
    OperationResult registerCourse(const std::string& mssv, const std::string& maLop);
    OperationResult joinWaitlist(const std::string& mssv,
                                 const std::string& maLop,
                                 const std::string& timestamp);
    OperationResult leaveWaitlist(const std::string& mssv, const std::string& maLop);
    OperationResult cancelRegistration(const std::string& mssv, const std::string& maLop);
    OperationResult cancelClass(const std::string& maLop);

    // --- Nhóm hàm mở & cập nhật lớp: Cao Chí Tường (CourseAdministration.cpp) ---
    OperationResult openClass(const LopHocPhan& lop);
    OperationResult updateClass(const LopHocPhan& lop);

    // --- Nhóm hàm điều tiết chỉ tiêu & xác nhận gợi ý: Nguyễn Xuân Đồng (CapacityManagement.cpp) ---
    OperationResult closeClass(const std::string& maLop);
    OperationResult increaseCapacity(const std::string& maLop, int newCapacity);
    OperationResult confirmAlternativeRegistration(const std::string& mssv,
                                                     const std::string& maLopThayThe);

private:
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
};

}  // namespace dsa
