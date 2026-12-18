#pragma once

// Owner: Cao Chí Tường (TUO-04)

#include "core/models/Types.hpp"

#include <vector>

namespace dsa {

class ScheduleBitmask {
public:
    ScheduleBitmask() = default;
    ~ScheduleBitmask() = default;

    bool hasConflict(const HoSoSinhVien& sv, const std::vector<KhungGioHoc>& lichHoc) const;
    bool addSchedule(HoSoSinhVien& sv, const std::vector<KhungGioHoc>& lichHoc) const;
    bool removeSchedule(HoSoSinhVien& sv, const std::vector<KhungGioHoc>& lichHoc) const;
};

}  // namespace dsa
