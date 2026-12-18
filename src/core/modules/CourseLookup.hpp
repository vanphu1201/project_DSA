#pragma once

// Owner: Trần Văn Phú (PHU-02 — MC1)

#include "core/models/Types.hpp"

#include <string>

namespace dsa {

class CourseLookup {
public:
    CourseLookup() = default;
    ~CourseLookup() = default;

    LopHocPhan* findClass(const std::string& maLop);
    bool insertClass(const LopHocPhan& lop);
    bool removeClass(const std::string& maLop);
};

}  // namespace dsa
