#include "core/modules/CourseRangeIndex.h"

// Owner: Cao Chí Tường (TUO-01 — MC2a)

namespace dsa {

bool CourseRangeIndex::insert(LopHocPhan* lop) {
    if (lop == nullptr || lop->maMon.empty() || lop->maLop.empty()) {
        return false;
    }
    const auto key = std::make_pair(lop->maMon, lop->maLop);
    return index_.emplace(key, lop).second;
}

bool CourseRangeIndex::remove(const std::string& maMon, const std::string& maLop) {
    if (maMon.empty() || maLop.empty()) {
        return false;
    }
    const auto key = std::make_pair(maMon, maLop);
    return index_.erase(key) > 0;
}

std::vector<LopHocPhan*> CourseRangeIndex::rangeQuery(const std::string& startCode,
                                                      const std::string& endCode) const {
    std::vector<LopHocPhan*> result;
    if (startCode > endCode) {
        return result;
    }

    const auto startKey = std::make_pair(startCode, std::string());
    for (auto it = index_.lower_bound(startKey); it != index_.end(); ++it) {
        if (it->first.first > endCode) {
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
