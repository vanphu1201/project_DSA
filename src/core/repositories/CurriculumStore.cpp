#include "core/repositories/CurriculumStore.h"

#include <algorithm>
#include <utility>

// Owner: Cao Chí Tường (TUO-02)

namespace dsa {

bool CurriculumStore::setCurriculum(const std::string& maNganh,
                                    const std::vector<std::string>& maMonList) {
    if (maNganh.empty()) {
        return false;
    }

    std::vector<std::string> cleaned;
    cleaned.reserve(maMonList.size());
    for (const std::string& maMon : maMonList) {
        if (!maMon.empty()) {
            cleaned.push_back(maMon);
        }
    }
    std::sort(cleaned.begin(), cleaned.end());
    cleaned.erase(std::unique(cleaned.begin(), cleaned.end()), cleaned.end());

    std::vector<std::string>* existing = curricula_.findValue(maNganh);
    if (existing != nullptr) {
        *existing = std::move(cleaned);
        return true;
    }

    return curricula_.insert(maNganh, cleaned);
}

bool CurriculumStore::isCourseInCurriculum(const std::string& maNganh,
                                           const std::string& maMon) const {
    if (maNganh.empty() || maMon.empty()) {
        return false;
    }
    const std::vector<std::string>* list = curricula_.findValue(maNganh);
    if (list == nullptr) {
        return false;
    }
    return std::binary_search(list->begin(), list->end(), maMon);
}

const std::vector<std::string>* CurriculumStore::getCurriculum(const std::string& maNganh) const {
    if (maNganh.empty()) {
        return nullptr;
    }
    return curricula_.findValue(maNganh);
}

bool CurriculumStore::hasCurriculum(const std::string& maNganh) const {
    if (maNganh.empty()) {
        return false;
    }
    return curricula_.contains(maNganh);
}

bool CurriculumStore::removeCurriculum(const std::string& maNganh) {
    if (maNganh.empty()) {
        return false;
    }
    return curricula_.remove(maNganh);
}

void CurriculumStore::reserve(std::size_t expectedCount) {
    curricula_.reserve(expectedCount);
}

void CurriculumStore::clear() {
    curricula_.clear();
}

std::size_t CurriculumStore::size() const {
    return curricula_.size();
}

bool CurriculumStore::empty() const {
    return curricula_.empty();
}

}  // namespace dsa
