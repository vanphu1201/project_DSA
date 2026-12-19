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
#include "core/repositories/CourseStore.h"
#include "core/repositories/CurriculumStore.h"
#include "core/repositories/StudentStore.h"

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
