#pragma once

// Owner: Cao Chí Tường (TUO-03 — YC2)
// Bộ kiểm tra điều kiện đăng ký dùng chung cho đăng ký chính thức, YC1 và YC4.

#include "core/models/Types.hpp"

#include <vector>

namespace dsa {

class EligibilityChecker {
public:
    EligibilityChecker() = default;
    ~EligibilityChecker() = default;

    OperationResult checkEligibility(const HoSoSinhVien& sv,
                                     const LopHocPhan& lop,
                                     bool checkCapacity = true) const;

    std::vector<LopHocPhan*> filterEligibleClasses(const HoSoSinhVien& sv,
                                                   const std::vector<LopHocPhan*>& candidates) const;
};

}  // namespace dsa
