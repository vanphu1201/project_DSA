#include "core/modules/OverloadManager.h"

#include <algorithm>
#include <cstddef>

// Owner: Nguyễn Xuân Đồng (DON-01, DON-02, DON-03, DON-06 — MC2b)

namespace dsa {

void OverloadManager::buildHeap(
    const std::vector<std::pair<std::string, std::size_t>>& entries) {
    heap_.buildHeap(entries);
}

std::string OverloadManager::getMostOverloaded() const {
    return heap_.topClass();
}

void OverloadManager::upsertOrUpdate(const std::string& maLop, std::size_t waitlistSize) {
    if (maLop.empty()) {
        return;
    }
    if (waitlistSize == 0) {
        heap_.remove(maLop);
        return;
    }
    heap_.upsert(maLop, waitlistSize);
}

bool OverloadManager::removeClass(const std::string& maLop) {
    return heap_.remove(maLop);
}

std::vector<std::pair<std::string, std::size_t>> OverloadManager::getActiveWaitlistClasses(
    std::size_t limit) const {
    if (limit == 0 || heap_.empty()) {
        return {};
    }

    auto result = heap_.snapshot();
    if (result.empty()) {
        return result;
    }

    const std::size_t count = std::min(limit, result.size());
    std::partial_sort(
        result.begin(),
        result.begin() + static_cast<std::ptrdiff_t>(count),
        result.end(),
        [](const auto& a, const auto& b) {
            if (a.second != b.second) {
                return a.second > b.second;
            }
            return a.first < b.first;
        });

    result.resize(count);
    return result;
}

std::vector<HeapSnapshotEntry> OverloadManager::getHeapSnapshot() const {
    return heap_.detailedSnapshot();
}

void OverloadManager::setTraceEnabled(bool enabled) {
    heap_.setTraceEnabled(enabled);
}

bool OverloadManager::isTraceEnabled() const {
    return heap_.isTraceEnabled();
}

const std::vector<HeapSiftEvent>& OverloadManager::getSiftTrace() const {
    return heap_.siftTrace();
}

void OverloadManager::clearSiftTrace() {
    heap_.clearSiftTrace();
}

}  // namespace dsa