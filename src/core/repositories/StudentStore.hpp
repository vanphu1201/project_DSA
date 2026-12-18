#pragma once

// Owner: Cao Chí Tường (TUO-02)

#include "core/models/Types.hpp"

#include <string>

namespace dsa {

class StudentStore {
public:
    StudentStore() = default;
    ~StudentStore() = default;

    HoSoSinhVien* findStudent(const std::string& mssv);
    bool upsertStudent(const HoSoSinhVien& sv);
};

}  // namespace dsa
