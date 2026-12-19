#include "core/modules/CourseRangeIndex.h"

#include <cctype>

// Owner: Cao Chí Tường (TUO-01 — MC2a)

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

bool CourseRangeIndex::insert(LopHocPhan* lop) {
    if (lop == nullptr) {
        return false;
    }
    const std::string monKey = normalizeCode(lop->maMon);
    const std::string lopKey = normalizeCode(lop->maLop);
    if (monKey.empty() || lopKey.empty()) {
        return false;
    }
    const auto key = std::make_pair(monKey, lopKey);
    return index_.emplace(key, lop).second;
}

bool CourseRangeIndex::remove(const std::string& maMon, const std::string& maLop) {
    const std::string monKey = normalizeCode(maMon);
    const std::string lopKey = normalizeCode(maLop);
    if (monKey.empty() || lopKey.empty()) {
        return false;
    }
    const auto key = std::make_pair(monKey, lopKey);
    return index_.erase(key) > 0;
}

std::vector<LopHocPhan*> CourseRangeIndex::rangeQuery(const std::string& startCode,
                                                      const std::string& endCode) const {
    std::vector<LopHocPhan*> result;
    const std::string startKeyStr = normalizeCode(startCode);
    const std::string endKeyStr = normalizeCode(endCode);
    if (startKeyStr.empty() || endKeyStr.empty() || startKeyStr > endKeyStr) {
        return result;
    }

    const auto startKey = std::make_pair(startKeyStr, std::string());
    for (auto it = index_.lower_bound(startKey); it != index_.end(); ++it) {
        if (it->first.first > endKeyStr) {
            break;
        }
        result.push_back(it->second);
    }
    return result;
}

std::size_t CourseRangeIndex::size() const {
    return index_.size();
}

bool CourseRangeIndex::empty() const {
    return index_.empty();
}

void CourseRangeIndex::clear() {
    index_.clear();
}

}  // namespace dsa
