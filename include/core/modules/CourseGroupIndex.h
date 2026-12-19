#pragma once

// Owner: Cao Chí Tường (TUO-02)
// Chỉ mục nhóm MaMon -> danh sách con trỏ LopHocPhan* (chỉ tham chiếu, không sở hữu).

#include "core/models/Types.h"
#include "core/structures/HashTable.h"

#include <cstddef>
#include <string>
#include <vector>

namespace dsa {

class CourseGroupIndex {
public:
    CourseGroupIndex() = default;
    ~CourseGroupIndex() = default;

    CourseGroupIndex(const CourseGroupIndex&) = delete;
    CourseGroupIndex& operator=(const CourseGroupIndex&) = delete;
    CourseGroupIndex(CourseGroupIndex&& other) noexcept = default;
    CourseGroupIndex& operator=(CourseGroupIndex&& other) noexcept = default;

    bool addClass(LopHocPhan* lop);
    bool removeClass(const std::string& maMon, const std::string& maLop);
    std::vector<LopHocPhan*> getClassesByCourse(const std::string& maMon) const;

    void reserve(std::size_t expectedCourses);
    void clear();

    std::size_t size() const;
    bool empty() const;

private:
    static std::string normalizeCode(const std::string& raw);

    HashTable<std::vector<LopHocPhan*>> groups_;
};

}  // namespace dsa
