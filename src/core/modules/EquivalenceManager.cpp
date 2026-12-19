#include "core/modules/EquivalenceManager.h"

#include <algorithm>
#include <cctype>

// Owner: Trần Gia Huy (HUY-01, HUY-02, HUY-03 — YC5)

namespace dsa {

    std::string EquivalenceManager::normalizeCode(const std::string& raw) {
        std::size_t start = 0;
        while (start < raw.size() &&
            std::isspace(static_cast<unsigned char>(raw[start])) != 0) {
            ++start;
        }
        std::size_t end = raw.size();
        while (end > start &&
            std::isspace(static_cast<unsigned char>(raw[end - 1])) != 0) {
            --end;
        }

        std::string out;
        out.reserve(end - start);
        for (std::size_t i = start; i < end; ++i) {
            out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(raw[i]))));
        }
        return out;
    }

    std::string EquivalenceManager::findRoot(const std::string& maMon) {
        const std::string code = normalizeCode(maMon);
        if (code.empty()) {
            return {};
        }
        return uf_.findRoot(code);
    }

    bool EquivalenceManager::isEquivalent(const std::string& maMonA, const std::string& maMonB) {
        const std::string a = normalizeCode(maMonA);
        const std::string b = normalizeCode(maMonB);
        if (a.empty() || b.empty()) {
            return false;
        }
        return uf_.isEquivalent(a, b);
    }

    std::vector<std::string> EquivalenceManager::getEquivalentGroup(const std::string& maMon) {
        const std::string code = normalizeCode(maMon);
        if (code.empty()) {
            return {};
        }
        return uf_.getEquivalentGroup(code);
    }

    bool EquivalenceManager::addEquivalence(const std::string& maMonA, const std::string& maMonB) {
        return addEquivalenceDetailed(maMonA, maMonB).merged;
    }

    const std::vector<QuyDinhTuongDuong>& EquivalenceManager::getOriginalRules() const {
        return originalRules_;
    }

    BuildGroupsResult EquivalenceManager::buildGroups(
        const std::vector<std::string>& validCourses,
        const std::vector<QuyDinhTuongDuong>& rules) {
        BuildGroupsResult result;
        originalRules_.clear();

        std::vector<std::string> normalizedCourses;
        normalizedCourses.reserve(validCourses.size());
        for (const std::string& raw : validCourses) {
            std::string code = normalizeCode(raw);
            if (!code.empty()) {
                normalizedCourses.push_back(std::move(code));
            }
        }

        // Pha 1: nạp V mã học phần hợp lệ (initBulk tự bỏ qua mã trùng)
        uf_.initBulk(normalizedCourses);
        result.validCourseCount = uf_.nodeCount();

        // Pha 2: chỉ gộp parent_/size_ cho cặp hợp lệ; chưa trộn members_
        for (const QuyDinhTuongDuong& rule : rules) {
            const std::string a = normalizeCode(rule.maMonA);
            const std::string b = normalizeCode(rule.maMonB);

            if (a.empty() || b.empty() || !uf_.contains(a) || !uf_.contains(b)) {
                ++result.skippedInvalidCount;
                result.warnings.push_back(
                    "Skipped invalid equivalence rule: (" + rule.maMonA + ", " + rule.maMonB + ")");
                continue;
            }
            if (a == b) {
                ++result.skippedDuplicateCount;
                continue;
            }
            if (uf_.uniteRaw(a, b)) {
                originalRules_.push_back(QuyDinhTuongDuong{ a, b });
                ++result.appliedRuleCount;
            }
            else {
                // Đã cùng nhóm (trùng trực tiếp, đảo ngược, hoặc trùng bắc cầu)
                ++result.skippedDuplicateCount;
            }
        }

        // Pha 3: gom V môn vào members_[root] một lượt rồi sort A-Z từng nhóm
        uf_.finalizeBulk();
        result.groupCount = uf_.getGroupCount();
        return result;
    }

    bool EquivalenceManager::registerCourse(const std::string& maMon) {
        const std::string code = normalizeCode(maMon);
        if (code.empty()) {
            return false;
        }
        return uf_.registerCourse(code);
    }

    bool EquivalenceManager::isValidCourse(const std::string& maMon) const {
        const std::string code = normalizeCode(maMon);
        if (code.empty()) {
            return false;
        }
        return uf_.contains(code);
    }

    EquivalenceUpdateResult EquivalenceManager::addEquivalenceDetailed(
        const std::string& maMonA,
        const std::string& maMonB) {
        EquivalenceUpdateResult update;
        const std::string a = normalizeCode(maMonA);
        const std::string b = normalizeCode(maMonB);

        if (a.empty() || b.empty()) {
            update.result = { false, "EMPTY_CODE", "Course code must not be empty." };
            return update;
        }
        if (!uf_.contains(a) || !uf_.contains(b)) {
            update.result = { false, "INVALID_COURSE",
                             "One or both course codes do not exist in the valid catalog." };
            return update;
        }
        if (a == b) {
            update.result = { false, "SELF_LOOP", "Cannot mark a course as equivalent to itself." };
            return update;
        }
        if (uf_.isEquivalent(a, b)) {
            update.result = { false, "ALREADY_EQUIVALENT",
                             "Courses already belong to the same equivalence group." };
            return update;
        }

        if (uf_.addEquivalenceWithSnapshot(a, b, update.snapshot)) {
            originalRules_.push_back(QuyDinhTuongDuong{ a, b });
            update.merged = true;
            update.result = { true, "MERGED",
                             "Merged equivalence groups for (" + a + ", " + b + ")." };
            return update;
        }

        update.result = { false, "MERGE_FAILED", "Failed to merge equivalence groups." };
        return update;
    }

    bool EquivalenceManager::hasEquivalentConflict(
        const std::string& targetMaMon,
        const std::vector<std::string>& studentCourses,
        std::string* outConflictCourse) {
        if (outConflictCourse != nullptr) {
            outConflictCourse->clear();
        }
        const std::string target = normalizeCode(targetMaMon);
        if (target.empty() || !uf_.contains(target)) {
            return false;
        }

        const std::string targetRoot = uf_.findRoot(target);
        for (const std::string& rawCourse : studentCourses) {
            const std::string course = normalizeCode(rawCourse);
            if (course.empty() || !uf_.contains(course)) {
                continue;
            }
            if (uf_.findRoot(course) == targetRoot) {
                if (outConflictCourse != nullptr) {
                    *outConflictCourse = course;
                }
                return true;
            }
        }
        return false;
    }

    bool EquivalenceManager::detectMergeConflict(
        const std::vector<std::string>& studentCourses,
        const MergeSnapshot& snapshot,
        HistoricalConflictPair* outPair) {
        if (snapshot.groupA.empty() || snapshot.groupB.empty()) {
            return false;
        }

        std::string hitA;
        std::string hitB;
        for (const std::string& rawCourse : studentCourses) {
            const std::string course = normalizeCode(rawCourse);
            if (course.empty()) {
                continue;
            }
            if (hitA.empty() &&
                std::binary_search(snapshot.groupA.begin(), snapshot.groupA.end(), course)) {
                hitA = course;
            }
            else if (hitB.empty() &&
                std::binary_search(snapshot.groupB.begin(), snapshot.groupB.end(), course)) {
                hitB = course;
            }

            if (!hitA.empty() && !hitB.empty()) {
                if (outPair != nullptr) {
                    *outPair = HistoricalConflictPair{ hitA, hitB };
                }
                return true;
            }
        }
        return false;
    }

    void EquivalenceManager::clear() {
        uf_.clear();
        originalRules_.clear();
    }

    int EquivalenceManager::getGroupCount() const {
        return uf_.getGroupCount();
    }

    std::size_t EquivalenceManager::validCourseCount() const {
        return uf_.nodeCount();
    }

}  // namespace dsa