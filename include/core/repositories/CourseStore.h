#pragma once

// Owner: Trần Văn Phú (PHU-02)
// Kho lưu trữ bản ghi LopHocPhan gốc duy nhất trong RAM.
// Chỉ CourseStore cấp phát và giải phóng mỗi LopHocPhan đúng một lần.

#include "core/models/Types.h"
#include "core/structures/HashTable.h"

#include <cstddef>
#include <functional>
#include <string>

namespace dsa {

class CourseStore {
public:
    CourseStore();
    ~CourseStore();

    CourseStore(const CourseStore&) = delete;
    CourseStore& operator=(const CourseStore&) = delete;
    CourseStore(CourseStore&& other) noexcept;
    CourseStore& operator=(CourseStore&& other) noexcept;

    LopHocPhan* findClass(const std::string& maLop);
    const LopHocPhan* findClass(const std::string& maLop) const;
    LopHocPhan* insertClass(const LopHocPhan& lop);
    bool removeClass(const std::string& maLop);
    bool contains(const std::string& maLop) const;

    void reserve(std::size_t expectedCount);
    void clear();

    std::size_t size() const;
    bool empty() const;

    void forEach(const std::function<void(const std::string&, LopHocPhan*)>& visitor);
    void forEach(const std::function<void(const std::string&, const LopHocPhan*)>& visitor) const;

private:
    HashTable<LopHocPhan*> index_;
};

}  // namespace dsa
