#pragma once

// Owner: Cao Chí Tường (TUO-02)
// Chỉ mục nhóm MaMon -> danh sách con trỏ LopHocPhan* (chỉ tham chiếu, không sở hữu).

#include "core/models/Types.hpp"

#include <string>
#include <vector>

namespace dsa {

class CourseGroupIndex {
public:
    CourseGroupIndex() = default;
    ~CourseGroupIndex() = default;

    bool addClass(LopHocPhan* lop);
    bool removeClass(const std::string& maMon, const std::string& maLop);
    std::vector<LopHocPhan*> getClassesByCourse(const std::string& maMon) const;
};

}  // namespace dsa
