#include "core/modules/OperationLog.hpp"

// Owner: Trần Gia Huy (HUY-06)

namespace dsa {

void OperationLog::append(const OperationLogEntry& entry) {
    entries_.push_back(entry);
}

const std::vector<OperationLogEntry>& OperationLog::entries() const {
    return entries_;
}

void OperationLog::clear() {
    entries_.clear();
}

}  // namespace dsa
