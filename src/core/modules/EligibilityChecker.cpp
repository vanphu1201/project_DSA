#include "core/modules/EligibilityChecker.h"

#include "core/modules/CourseGroupIndex.h"
#include "core/modules/EquivalenceManager.h"
#include "core/modules/ScheduleBitmask.h"
#include "core/repositories/CourseStore.h"
#include "core/repositories/CurriculumStore.h"
#include "core/structures/HashTable.h"

#include <algorithm>
#include <cctype>
#include <cstddef>

// Owner: Cao Chí Tường (TUO-03 — YC2)

namespace dsa {

namespace {

void sortEligibleResult(std::vector<LopHocPhan*>& result) {
    std::sort(result.begin(), result.end(), [](const LopHocPhan* a, const LopHocPhan* b) {
        if (a->maMon != b->maMon) {
            return a->maMon < b->maMon;
        }
        return a->maLop < b->maLop;
    });
}

}  // namespace

void EligibilityChecker::setContext(const CurriculumStore* curriculumStore,
                                    const CourseStore* courseStore,
                                    EquivalenceManager* equivalenceManager,
                                    const ScheduleBitmask* scheduleBitmask,
                                    const CourseGroupIndex* courseGroupIndex) {
    curriculumStore_ = curriculumStore;
    courseStore_ = courseStore;
    equivalenceManager_ = equivalenceManager;
    scheduleBitmask_ = scheduleBitmask;
    courseGroupIndex_ = courseGroupIndex;
}

std::string EligibilityChecker::normalizeCode(const std::string& raw) {
    std::size_t start = 0;
    while (start < raw.size() && std::isspace(static_cast<unsigned char>(raw[start])) != 0) {
        ++start;
    }

    std::size_t end = raw.size();
    while (end > start && std::isspace(static_cast<unsigned char>(raw[end - 1])) != 0) {
        --end;
    }

    std::string normalized;
    normalized.reserve(end - start);
    for (std::size_t i = start; i < end; ++i) {
        normalized.push_back(
            static_cast<char>(std::toupper(static_cast<unsigned char>(raw[i]))));
    }
    return normalized;
}

std::string EligibilityChecker::canonicalCourseKey(const std::string& maMon) const {
    const std::string code = normalizeCode(maMon);
    if (code.empty()) {
        return {};
    }
    if (equivalenceManager_ != nullptr) {
        const std::string root = normalizeCode(equivalenceManager_->findRoot(code));
        if (!root.empty()) {
            return root;
        }
    }
    return code;
}

bool EligibilityChecker::isSameCourseGroup(const std::string& maMonA,
                                           const std::string& maMonB) const {
    const std::string codeA = normalizeCode(maMonA);
    const std::string codeB = normalizeCode(maMonB);
    if (codeA.empty() || codeB.empty()) {
        return false;
    }
    if (codeA == codeB) {
        return true;
    }
    if (equivalenceManager_ != nullptr) {
        if (equivalenceManager_->isEquivalent(codeA, codeB)) {
            return true;
        }
        const std::string rootA = normalizeCode(equivalenceManager_->findRoot(codeA));
        const std::string rootB = normalizeCode(equivalenceManager_->findRoot(codeB));
        if (!rootA.empty() && rootA == rootB) {
            return true;
        }
    }
    return false;
}

bool EligibilityChecker::isCourseInStudentCurriculum(const std::string& maNganh,
                                                     const std::string& normalizedMaMon) const {
    if (curriculumStore_ == nullptr) {
        return true;
    }
    if (curriculumStore_->isCourseInCurriculum(maNganh, normalizedMaMon)) {
        return true;
    }
    if (equivalenceManager_ != nullptr) {
        const std::vector<std::string> group =
            equivalenceManager_->getEquivalentGroup(normalizedMaMon);
        for (const std::string& eqMon : group) {
            const std::string normEq = normalizeCode(eqMon);
            if (!normEq.empty() && curriculumStore_->isCourseInCurriculum(maNganh, normEq)) {
                return true;
            }
        }
    }
    return false;
}

void EligibilityChecker::buildExcludedCourses(const HoSoSinhVien& sv,
                                              HashTable<std::string>& excluded) const {
    // Chỉ loại trừ môn ĐÃ ĐẠT (monDaDat) và môn ĐANG GIỮ SUẤT CHÍNH THỨC (lopChinhThuc).
    // Tuyệt đối KHÔNG loại trừ theo sv.lopDangCho (quy tắc xếp chờ song song).
    const std::size_t expectedCount = sv.monDaDat.size() + sv.lopChinhThuc.size();
    if (expectedCount > 0) {
        excluded.reserve(expectedCount);
    }

    for (const std::string& passedMon : sv.monDaDat) {
        const std::string key = canonicalCourseKey(passedMon);
        if (!key.empty()) {
            excluded.insert(key, "PASSED");
        }
    }

    if (courseStore_ == nullptr) {
        return;
    }
    for (const std::string& enrolledMaLop : sv.lopChinhThuc) {
        const LopHocPhan* enrolledClass = courseStore_->findClass(enrolledMaLop);
        if (enrolledClass == nullptr) {
            continue;
        }
        const std::string key = canonicalCourseKey(enrolledClass->maMon);
        if (!key.empty()) {
            excluded.insert(key, "ENROLLED");
        }
    }
}

OperationResult EligibilityChecker::checkEligibilityInternal(
    const HoSoSinhVien& sv,
    const LopHocPhan& lop,
    bool checkCapacity,
    bool checkCurriculum,
    const HashTable<std::string>* excludedCourses) const {
    const std::string targetLop = normalizeCode(lop.maLop);
    const std::string targetMon = normalizeCode(lop.maMon);
    if (targetLop.empty() || targetMon.empty()) {
        return {false, "INVALID_CLASS", "Thong tin ma lop hoac ma mon khong hop le"};
    }

    if (lop.trangThai != ClassStatus::OPEN) {
        return {false, "CLASS_CLOSED", "Lop hoc phan da dong"};
    }

    if (checkCapacity && (lop.chiTieu <= 0 || lop.siSo >= lop.chiTieu)) {
        return {false, "CLASS_FULL", "Lop hoc phan da day"};
    }

    if (checkCurriculum && curriculumStore_ != nullptr) {
        if (!isCourseInStudentCurriculum(sv.maNganh, targetMon)) {
            return {false, "NOT_IN_CURRICULUM", "Mon hoc khong thuoc CTDT cua sinh vien"};
        }
    }

    // Kiểm tra trùng chính mã lớp đang giữ suất chính thức (không chặn lopDangCho)
    for (const std::string& enrolledMaLop : sv.lopChinhThuc) {
        if (normalizeCode(enrolledMaLop) == targetLop) {
            return {false, "ALREADY_ENROLLED", "Sinh vien da dang ky chinh thuc lop nay"};
        }
    }

    if (excludedCourses != nullptr) {
        const std::string targetKey = canonicalCourseKey(targetMon);
        const std::string* reason = excludedCourses->findValue(targetKey);
        if (reason != nullptr) {
            if (*reason == "PASSED") {
                return {false, "COURSE_ALREADY_PASSED",
                        "Sinh vien da dat mon hoc nay hoac mon tuong duong"};
            }
            return {false, "DUPLICATE_ACTIVE_COURSE",
                    "Sinh vien dang hoc chinh thuc mon nay hoac mon tuong duong"};
        }
    } else {
        for (const std::string& passedMon : sv.monDaDat) {
            if (isSameCourseGroup(passedMon, targetMon)) {
                return {false, "COURSE_ALREADY_PASSED",
                        "Sinh vien da dat mon hoc nay hoac mon tuong duong"};
            }
        }
        if (courseStore_ != nullptr) {
            for (const std::string& enrolledMaLop : sv.lopChinhThuc) {
                const LopHocPhan* enrolledClass = courseStore_->findClass(enrolledMaLop);
                if (enrolledClass != nullptr &&
                    isSameCourseGroup(enrolledClass->maMon, targetMon)) {
                    return {false, "DUPLICATE_ACTIVE_COURSE",
                            "Sinh vien dang hoc chinh thuc mon nay hoac mon tuong duong"};
                }
            }
        }
    }

    const int creditLimit =
        (sv.gioiHanTinChi > 0) ? sv.gioiHanTinChi : kDefaultCreditLimit;
    if (lop.tinChi < 0 || sv.tongTinChi + lop.tinChi > creditLimit) {
        return {false, "CREDIT_LIMIT_EXCEEDED", "Vuot gioi han tin chi cho phep"};
    }

    if (!ScheduleBitmask::isValidSchedule(lop.lichHoc)) {
        return {false, "INVALID_SCHEDULE", "Lich hoc cua lop khong hop le"};
    }
    if (scheduleBitmask_ != nullptr && scheduleBitmask_->hasConflict(sv, lop.lichHoc)) {
        return {false, "SCHEDULE_CONFLICT", "Trung thoi khoa bieu voi lop da dang ky"};
    }

    return {true, "OK", "Du dieu kien dang ky"};
}

OperationResult EligibilityChecker::checkEligibility(const HoSoSinhVien& sv,
                                                     const LopHocPhan& lop,
                                                     bool checkCapacity) const {
    return checkEligibilityInternal(sv, lop, checkCapacity, true, nullptr);
}

std::vector<LopHocPhan*> EligibilityChecker::filterEligibleClasses(
    const HoSoSinhVien& sv,
    const std::vector<LopHocPhan*>& candidates) const {
    std::vector<LopHocPhan*> result;
    if (candidates.empty()) {
        return result;
    }

    HashTable<std::string> excluded;
    buildExcludedCourses(sv, excluded);

    HashTable<int> seenMaLop;
    seenMaLop.reserve(candidates.size());

    for (LopHocPhan* lop : candidates) {
        if (lop == nullptr) {
            continue;
        }
        const std::string lopKey = normalizeCode(lop->maLop);
        if (lopKey.empty() || !seenMaLop.insert(lopKey, 1)) {
            continue;
        }
        if (checkEligibilityInternal(sv, *lop, true, true, &excluded).ok) {
            result.push_back(lop);
        }
    }

    sortEligibleResult(result);
    return result;
}

std::vector<LopHocPhan*> EligibilityChecker::filterEligibleClassesForStudent(
    const HoSoSinhVien& sv) const {
    std::vector<LopHocPhan*> result;
    if (curriculumStore_ == nullptr || courseGroupIndex_ == nullptr) {
        return result;
    }

    const std::vector<std::string>* courses = curriculumStore_->getCurriculum(sv.maNganh);
    if (courses == nullptr || courses->empty()) {
        return result;
    }

    HashTable<std::string> excluded;
    buildExcludedCourses(sv, excluded);

    HashTable<int> seenMaLop;
    for (const std::string& maMon : *courses) {
        const std::string monKey = canonicalCourseKey(maMon);
        if (monKey.empty() || excluded.contains(monKey)) {
            continue;
        }

        const std::vector<LopHocPhan*> classes = courseGroupIndex_->getClassesByCourse(maMon);
        for (LopHocPhan* lop : classes) {
            if (lop == nullptr) {
                continue;
            }
            const std::string lopKey = normalizeCode(lop->maLop);
            if (lopKey.empty() || !seenMaLop.insert(lopKey, 1)) {
                continue;
            }
            if (checkEligibilityInternal(sv, *lop, true, false, &excluded).ok) {
                result.push_back(lop);
            }
        }
    }

    sortEligibleResult(result);
    return result;
}

}  // namespace dsa
