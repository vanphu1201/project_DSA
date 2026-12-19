#pragma once

// Owner: Cao Chí Tường (TUO-01 — MC2a)
// Dùng std::map khóa (MaMon, MaLop) theo thiết kế D3; lưu tham chiếu LopHocPhan* không sở hữu.

#include "core/models/Types.h"

#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace dsa {

class CourseRangeIndex {
public:
    CourseRangeIndex() = default;
    ~CourseRangeIndex() = default;

    bool insert(LopHocPhan* lop);
    bool remove(const std::string& maMon, const std::string& maLop);
    std::vector<LopHocPhan*> rangeQuery(const std::string& startCode, const std::string& endCode) const;

    std::size_t size() const;
    bool empty() const;
    void clear();

private:
    std::map<std::pair<std::string, std::string>, LopHocPhan*> index_;
};

}  // namespace dsa
