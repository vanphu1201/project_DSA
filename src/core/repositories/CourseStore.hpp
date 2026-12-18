#pragma once

// Owner: Trần Văn Phú (PHU-02)
// Kho lưu trữ bản ghi LopHocPhan gốc duy nhất trong RAM.

#include "core/models/Types.hpp"

#include <string>

namespace dsa {

class CourseStore {
public:
    CourseStore() = default;
    ~CourseStore() = default;

    LopHocPhan* findClass(const std::string& maLop);
    const LopHocPhan* findClass(const std::string& maLop) const;
    LopHocPhan* insertClass(const LopHocPhan& lop);
    bool removeClass(const std::string& maLop);
};

}  // namespace dsa
