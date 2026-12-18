#pragma once

// Owner: Cao Chí Tường (TUO-02)

#include <string>
#include <vector>

namespace dsa {

class CurriculumStore {
public:
    CurriculumStore() = default;
    ~CurriculumStore() = default;

    bool setCurriculum(const std::string& maNganh, const std::vector<std::string>& maMonList);
    bool isCourseInCurriculum(const std::string& maNganh, const std::string& maMon) const;
};

}  // namespace dsa
