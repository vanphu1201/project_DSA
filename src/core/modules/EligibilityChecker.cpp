#include "core/modules/EligibilityChecker.hpp"

// Owner: Cao Chí Tường (TUO-03 — YC2)

namespace dsa {

OperationResult EligibilityChecker::checkEligibility(const HoSoSinhVien& sv,
                                                     const LopHocPhan& lop,
                                                     bool checkCapacity) const {
    // TODO(TUO-03): Kiểm tra CTĐT, môn đã đạt/đang học cùng nhóm, tín chỉ, trạng thái, chỗ, trùng lịch
    (void)sv;
    (void)lop;
    (void)checkCapacity;
    return {false, "NOT_IMPLEMENTED", "EligibilityChecker::checkEligibility chưa cài đặt"};
}

std::vector<LopHocPhan*> EligibilityChecker::filterEligibleClasses(
    const HoSoSinhVien& sv,
    const std::vector<LopHocPhan*>& candidates) const {
    // TODO(TUO-03)
    (void)sv;
    (void)candidates;
    return {};
}

}  // namespace dsa
