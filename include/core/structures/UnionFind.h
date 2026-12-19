#pragma once

// Owner: Trần Gia Huy (HUY-01)

#include <string>
#include <vector>

namespace dsa {

class UnionFind {
public:
    UnionFind() = default;
    ~UnionFind() = default;

    std::string findRoot(const std::string& maMon);
    bool isEquivalent(const std::string& maMonA, const std::string& maMonB);
    std::vector<std::string> getEquivalentGroup(const std::string& maMon);
    bool addEquivalence(const std::string& maMonA, const std::string& maMonB);
};

}  // namespace dsa
