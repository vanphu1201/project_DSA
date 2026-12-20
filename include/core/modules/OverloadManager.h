#pragma once

// Owner: Nguyễn Xuân Đồng (DON-01, DON-02, DON-03 — MC2b)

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

private:
    IndexedMaxHeap heap_;
};

}  // namespace dsa