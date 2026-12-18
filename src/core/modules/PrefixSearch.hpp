#pragma once

// Owner: Trần Thành Công (CON-01, CON-02, CON-03 — YC3)

#include "core/models/Types.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace dsa {

class PrefixSearch {
public:
    PrefixSearch() = default;
    ~PrefixSearch() = default;

    bool insert(LopHocPhan* lop);
    bool remove(const std::string& maLop);
    std::vector<LopHocPhan*> searchPrefix(const std::string& prefix, std::size_t limit) const;
    void updateAvailability(const std::string& maLop);
};

}  // namespace dsa
