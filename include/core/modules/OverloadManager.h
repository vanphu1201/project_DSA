#pragma once

// Owner: Nguyễn Xuân Đồng (DON-01, DON-02, DON-03, DON-06 — MC2b)

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/structures/IndexedMaxHeap.h"

namespace dsa {

class OverloadManager {
public:
    OverloadManager() = default;
    ~OverloadManager() = default;

    void buildHeap(const std::vector<std::pair<std::string, std::size_t>>& entries);
    std::string getMostOverloaded() const;
    void upsertOrUpdate(const std::string& maLop, std::size_t waitlistSize);
    bool removeClass(const std::string& maLop);
    std::vector<std::pair<std::string, std::size_t>> getActiveWaitlistClasses(std::size_t limit) const;

    const IndexedMaxHeap& heap() const { return heap_; }

    // DON-06: snapshot chi tiết và trace sự kiện sift cho giao diện web (không lộ con trỏ thô)
    std::vector<HeapSnapshotEntry> getHeapSnapshot() const;
    void setTraceEnabled(bool enabled);
    bool isTraceEnabled() const;
    const std::vector<HeapSiftEvent>& getSiftTrace() const;
    void clearSiftTrace();

private:
    IndexedMaxHeap heap_;
};

}  // namespace dsa