#pragma once

// Owner: Cao Chí Tường (TUO-03 — YC2)
// Bộ kiểm tra điều kiện đăng ký dùng chung cho đăng ký chính thức, YC1 và YC4.

#include "core/models/Types.h"

#include <string>
#include <vector>

namespace dsa {

class CourseGroupIndex;
class CourseStore;
class CurriculumStore;
class EquivalenceManager;
class ScheduleBitmask;

template <typename V>
class HashTable;

class EligibilityChecker {
public:
    static constexpr int kDefaultCreditLimit = 28;

    EligibilityChecker() = default;
    ~EligibilityChecker() = default;

    void setContext(const CurriculumStore* curriculumStore,
                    const CourseStore* courseStore,
                    EquivalenceManager* equivalenceManager,
                    const ScheduleBitmask* scheduleBitmask,
                    const CourseGroupIndex* courseGroupIndex = nullptr);

    OperationResult checkEligibility(const HoSoSinhVien& sv,
                                     const LopHocPhan& lop,
                                     bool checkCapacity = true) const;

    std::vector<LopHocPhan*> filterEligibleClasses(const HoSoSinhVien& sv,
                                                   const std::vector<LopHocPhan*>& candidates) const;

    std::vector<LopHocPhan*> filterEligibleClassesForStudent(const HoSoSinhVien& sv) const;

private:
    static std::string normalizeCode(const std::string& raw);
    std::string canonicalCourseKey(const std::string& maMon) const;
    bool isSameCourseGroup(const std::string& maMonA, const std::string& maMonB) const;
    bool isCourseInStudentCurriculum(const std::string& maNganh,
                                     const std::string& normalizedMaMon) const;
    void buildExcludedCourses(const HoSoSinhVien& sv, HashTable<std::string>& excluded) const;
    OperationResult checkEligibilityInternal(const HoSoSinhVien& sv,
                                             const LopHocPhan& lop,
                                             bool checkCapacity,
                                             bool checkCurriculum,
                                             const HashTable<std::string>* excludedCourses) const;

    const CurriculumStore* curriculumStore_ = nullptr;
    const CourseStore* courseStore_ = nullptr;
    EquivalenceManager* equivalenceManager_ = nullptr;
    const ScheduleBitmask* scheduleBitmask_ = nullptr;
    const CourseGroupIndex* courseGroupIndex_ = nullptr;
};

}  // namespace dsa
