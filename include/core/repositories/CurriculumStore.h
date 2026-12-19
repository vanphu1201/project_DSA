#pragma once

// Owner: Cao Chí Tường (TUO-02)

#include "core/structures/HashTable.h"

#include <cstddef>
#include <string>
#include <vector>

namespace dsa {

class CurriculumStore {
public:
    CurriculumStore() = default;
    ~CurriculumStore() = default;

    CurriculumStore(const CurriculumStore&) = delete;
    CurriculumStore& operator=(const CurriculumStore&) = delete;
    CurriculumStore(CurriculumStore&& other) noexcept = default;
    CurriculumStore& operator=(CurriculumStore&& other) noexcept = default;

    bool setCurriculum(const std::string& maNganh, const std::vector<std::string>& maMonList);
    bool isCourseInCurriculum(const std::string& maNganh, const std::string& maMon) const;
    const std::vector<std::string>* getCurriculum(const std::string& maNganh) const;
    bool hasCurriculum(const std::string& maNganh) const;
    bool removeCurriculum(const std::string& maNganh);

    void reserve(std::size_t expectedCount);
    void clear();

    std::size_t size() const;
    bool empty() const;

private:
    HashTable<std::vector<std::string>> curricula_;
};

}  // namespace dsa
