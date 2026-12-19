#include "core/modules/ScheduleBitmask.h"

#include <cstddef>

// Owner: Cao Chí Tường (TUO-04)

namespace dsa {

bool ScheduleBitmask::isValidSlot(const KhungGioHoc& slot) {
    if (slot.thu < kMinDay || slot.thu > kMaxDay) {
        return false;
    }
    if (slot.tietBatDau < kMinPeriod || slot.tietKetThuc > kMaxPeriod) {
        return false;
    }
    return slot.tietBatDau <= slot.tietKetThuc;
}

std::uint16_t ScheduleBitmask::buildSlotMask(const KhungGioHoc& slot) {
    std::uint16_t mask = 0;
    for (int tiet = slot.tietBatDau; tiet <= slot.tietKetThuc; ++tiet) {
        const unsigned int bit = 1U << static_cast<unsigned int>(tiet - kMinPeriod);
        mask = static_cast<std::uint16_t>(mask | bit);
    }
    return mask;
}

bool ScheduleBitmask::buildScheduleMasks(const std::vector<KhungGioHoc>& lichHoc,
                                         std::array<std::uint16_t, 7>& outMasks,
                                         bool rejectInternalOverlap) {
    outMasks.fill(0);
    for (const KhungGioHoc& slot : lichHoc) {
        if (!isValidSlot(slot)) {
            return false;
        }
        const std::size_t dayIdx = static_cast<std::size_t>(slot.thu - kMinDay);
        const std::uint16_t slotMask = buildSlotMask(slot);
        if (rejectInternalOverlap && (outMasks[dayIdx] & slotMask) != 0U) {
            return false;
        }
        outMasks[dayIdx] = static_cast<std::uint16_t>(outMasks[dayIdx] | slotMask);
    }
    return true;
}

bool ScheduleBitmask::isValidSchedule(const std::vector<KhungGioHoc>& lichHoc) {
    std::array<std::uint16_t, 7> masks{};
    return buildScheduleMasks(lichHoc, masks, true);
}

bool ScheduleBitmask::hasConflict(const HoSoSinhVien& sv,
                                  const std::vector<KhungGioHoc>& lichHoc) const {
    std::array<std::uint16_t, 7> masks{};
    if (!buildScheduleMasks(lichHoc, masks, true)) {
        return true;
    }
    for (std::size_t d = 0; d < sv.tkb.size(); ++d) {
        if ((sv.tkb[d] & masks[d]) != 0U) {
            return true;
        }
    }
    return false;
}

bool ScheduleBitmask::addSchedule(HoSoSinhVien& sv,
                                  const std::vector<KhungGioHoc>& lichHoc) const {
    std::array<std::uint16_t, 7> masks{};
    if (!buildScheduleMasks(lichHoc, masks, true)) {
        return false;
    }
    for (std::size_t d = 0; d < sv.tkb.size(); ++d) {
        if ((sv.tkb[d] & masks[d]) != 0U) {
            return false;
        }
    }
    for (std::size_t d = 0; d < sv.tkb.size(); ++d) {
        sv.tkb[d] = static_cast<std::uint16_t>(sv.tkb[d] | masks[d]);
    }
    return true;
}

bool ScheduleBitmask::removeSchedule(HoSoSinhVien& sv,
                                     const std::vector<KhungGioHoc>& lichHoc) const {
    std::array<std::uint16_t, 7> masks{};
    if (!buildScheduleMasks(lichHoc, masks, false)) {
        return false;
    }
    for (std::size_t d = 0; d < sv.tkb.size(); ++d) {
        sv.tkb[d] = static_cast<std::uint16_t>(sv.tkb[d] & static_cast<std::uint16_t>(~masks[d]));
    }
    return true;
}

}  // namespace dsa
