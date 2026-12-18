#pragma once

// Owner: Trần Gia Huy (HUY-06)

#include "core/models/Types.hpp"

#include <vector>

namespace dsa {

class OperationLog {
public:
    OperationLog() = default;
    ~OperationLog() = default;

    void append(const OperationLogEntry& entry);
    const std::vector<OperationLogEntry>& entries() const;
    void clear();

private:
    std::vector<OperationLogEntry> entries_;
};

}  // namespace dsa
