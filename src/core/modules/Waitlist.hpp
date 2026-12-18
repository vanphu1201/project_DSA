#pragma once

// Owner: Trần Văn Phú (PHU-03 — YC1)

#include "core/models/Types.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace dsa {

class Waitlist {
public:
    Waitlist() = default;
    ~Waitlist() = default;

    bool enqueue(const std::string& mssv, const std::string& timestamp);
    bool remove(const std::string& mssv);
    const WaitlistNode* front() const;
    std::size_t size() const;
    std::vector<WaitlistNode> getWaitingStudents() const;
};

}  // namespace dsa
