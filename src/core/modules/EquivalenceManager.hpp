#pragma once

// Owner: Trần Gia Huy (HUY-01, HUY-02, HUY-03 — YC5)

#include "core/models/Types.hpp"

#include <string>
#include <vector>

namespace dsa {

class EquivalenceManager {
public:
    EquivalenceManager() = default;
    ~EquivalenceManager() = default;

    std::string findRoot(const std::string& maMon);
    bool isEquivalent(const std::string& maMonA, const std::string& maMonB);
    std::vector<std::string> getEquivalentGroup(const std::string& maMon);
    bool addEquivalence(const std::string& maMonA, const std::string& maMonB);
    const std::vector<QuyDinhTuongDuong>& getOriginalRules() const;

private:
    std::vector<QuyDinhTuongDuong> originalRules_;
};

}  // namespace dsa
