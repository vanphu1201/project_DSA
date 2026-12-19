#pragma once

// Owner: Cao Chí Tường (TUO-04)

#include "core/models/Types.h"

#include <array>
#include <cstdint>
#include <vector>

namespace dsa {

class ScheduleBitmask {
public:
    // Giả định tạm theo DATA_SCHEMA mục 4 & fixture:
    // Thứ 2..Chủ nhật <-> 2..8 (ánh xạ chỉ số 0..6), tiết 1..16 <-> bit 0..15.
    static constexpr int kMinDay = 2;
    static constexpr int kMaxDay = 8;
    static constexpr int kMinPeriod = 1;
    static constexpr int kMaxPeriod = 16;

    ScheduleBitmask() = default;
    ~ScheduleBitmask() = default;

    static bool isValidSchedule(const std::vector<KhungGioHoc>& lichHoc);

    bool hasConflict(const HoSoSinhVien& sv, const std::vector<KhungGioHoc>& lichHoc) const;
    bool addSchedule(HoSoSinhVien& sv, const std::vector<KhungGioHoc>& lichHoc) const;
    bool removeSchedule(HoSoSinhVien& sv, const std::vector<KhungGioHoc>& lichHoc) const;

private:
    static bool isValidSlot(const KhungGioHoc& slot);
    static std::uint16_t buildSlotMask(const KhungGioHoc& slot);
    static bool buildScheduleMasks(const std::vector<KhungGioHoc>& lichHoc,
                                   std::array<std::uint16_t, 7>& outMasks,
                                   bool rejectInternalOverlap);
};

}  // namespace dsa
