#pragma once

// Owner: Nguyễn Xuân Đồng (DON-03, DON-04 — YC4)

#include "core/models/Types.hpp"

#include <string>
#include <vector>

namespace dsa {

class AlternativeSuggestion {
public:
    AlternativeSuggestion() = default;
    ~AlternativeSuggestion() = default;

    std::vector<LopHocPhan*> suggestAlternatives(const HoSoSinhVien& sv,
                                                 const std::string& maLopHienTai) const;
};

}  // namespace dsa
