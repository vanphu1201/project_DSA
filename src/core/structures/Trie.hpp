#pragma once

// Owner: Trần Thành Công (CON-01)

#include "core/models/Types.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace dsa {

class Trie {
public:
    Trie() = default;
    ~Trie() = default;

    bool insert(const std::string& key, LopHocPhan* lop);
    bool remove(const std::string& maLop);
    std::vector<LopHocPhan*> searchPrefix(const std::string& prefix, std::size_t limit) const;
    void updateAvailability(const std::string& maLop);
};

}  // namespace dsa
