#include "core/modules/CourseGroupIndex.h"

#include <cctype>

// Owner: Cao Chí Tường (TUO-02)

namespace dsa {

std::string CourseGroupIndex::normalizeCode(const std::string& raw) {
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

bool CourseGroupIndex::addClass(LopHocPhan* lop) {
    if (lop == nullptr) {
        return false;
    }

    const std::string monKey = normalizeCode(lop->maMon);
    const std::string lopKey = normalizeCode(lop->maLop);
    if (monKey.empty() || lopKey.empty()) {
        return false;
    }

    std::vector<LopHocPhan*>* bucket = groups_.findValue(monKey);
    if (bucket != nullptr) {
        for (const LopHocPhan* item : *bucket) {
            if (item == lop || (item != nullptr && normalizeCode(item->maLop) == lopKey)) {
                return false;
            }
        }
        bucket->push_back(lop);
        return true;
    }

    std::vector<LopHocPhan*> list;
    list.push_back(lop);
    return groups_.insert(monKey, list);
}

bool CourseGroupIndex::removeClass(const std::string& maMon, const std::string& maLop) {
    const std::string monKey = normalizeCode(maMon);
    const std::string lopKey = normalizeCode(maLop);
    if (monKey.empty() || lopKey.empty()) {
        return false;
    }

    std::vector<LopHocPhan*>* bucket = groups_.findValue(monKey);
    if (bucket == nullptr) {
        return false;
    }

    for (auto it = bucket->begin(); it != bucket->end(); ++it) {
        if (*it != nullptr && normalizeCode((*it)->maLop) == lopKey) {
            // Chỉ gỡ tham chiếu khỏi chỉ mục; tuyệt đối không delete LopHocPhan*.
            bucket->erase(it);
            if (bucket->empty()) {
                groups_.remove(monKey);
            }
            return true;
        }
    }
    return false;
}

std::vector<LopHocPhan*> CourseGroupIndex::getClassesByCourse(const std::string& maMon) const {
    const std::string monKey = normalizeCode(maMon);
    if (monKey.empty()) {
        return {};
    }

    const std::vector<LopHocPhan*>* bucket = groups_.findValue(monKey);
    if (bucket == nullptr) {
        return {};
    }
    return *bucket;
}

void CourseGroupIndex::reserve(std::size_t expectedCourses) {
    groups_.reserve(expectedCourses);
}

void CourseGroupIndex::clear() {
    // Chỉ xóa danh sách tham chiếu trong bảng băm; không delete LopHocPhan*.
    groups_.clear();
}

std::size_t CourseGroupIndex::size() const {
    return groups_.size();
}

bool CourseGroupIndex::empty() const {
    return groups_.empty();
}

}  // namespace dsa
