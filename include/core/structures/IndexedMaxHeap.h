#pragma once

// Owner: Nguyễn Xuân Đồng (DON-01, DON-02)

#include <cstddef>
#include <string>

namespace dsa {

class IndexedMaxHeap {
public:
    IndexedMaxHeap() = default;
    ~IndexedMaxHeap() = default;

    void upsert(const std::string& maLop, std::size_t waitlistSize);
    bool remove(const std::string& maLop);
    std::string topClass() const;
    bool empty() const;
    std::size_t size() const;
};

}  // namespace dsa
