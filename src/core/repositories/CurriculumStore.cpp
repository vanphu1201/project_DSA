#include "core/repositories/CurriculumStore.h"

#include <algorithm>
#include <cctype>
#include <utility>

// Owner: Cao Chí Tường (TUO-02)

namespace dsa {

namespace {

std::string normalizeCode(const std::string& raw) {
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

}  // namespace

bool CurriculumStore::setCurriculum(const std::string& maNganh,
                                    const std::vector<std::string>& maMonList) {
    const std::string nganhKey = normalizeCode(maNganh);
    if (nganhKey.empty()) {
        return false;
    }

    std::vector<std::string> cleaned;
    cleaned.reserve(maMonList.size());
    for (const std::string& maMon : maMonList) {
        const std::string monKey = normalizeCode(maMon);
        if (!monKey.empty()) {
            cleaned.push_back(monKey);
        }
    }
    std::sort(cleaned.begin(), cleaned.end());
    cleaned.erase(std::unique(cleaned.begin(), cleaned.end()), cleaned.end());

    std::vector<std::string>* existing = curricula_.findValue(nganhKey);
    if (existing != nullptr) {
        *existing = std::move(cleaned);
        return true;
    }

    return curricula_.insert(nganhKey, cleaned);
}

bool CurriculumStore::isCourseInCurriculum(const std::string& maNganh,
                                           const std::string& maMon) const {
    const std::string nganhKey = normalizeCode(maNganh);
    const std::string monKey = normalizeCode(maMon);
    if (nganhKey.empty() || monKey.empty()) {
        return false;
    }
    const std::vector<std::string>* list = curricula_.findValue(nganhKey);
    if (list == nullptr) {
        return false;
    }
    return std::binary_search(list->begin(), list->end(), monKey);
}

const std::vector<std::string>* CurriculumStore::getCurriculum(const std::string& maNganh) const {
    const std::string nganhKey = normalizeCode(maNganh);
    if (nganhKey.empty()) {
        return nullptr;
    }
    return curricula_.findValue(nganhKey);
}

bool CurriculumStore::hasCurriculum(const std::string& maNganh) const {
    const std::string nganhKey = normalizeCode(maNganh);
    if (nganhKey.empty()) {
        return false;
    }
    return curricula_.contains(nganhKey);
}

bool CurriculumStore::removeCurriculum(const std::string& maNganh) {
    const std::string nganhKey = normalizeCode(maNganh);
    if (nganhKey.empty()) {
        return false;
    }
    return curricula_.remove(nganhKey);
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
