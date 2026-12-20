#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/structures/HashTable.h"

namespace dsa {

class IndexedMaxHeap {
public:
    void upsert(const std::string& maLop, std::size_t waitlistSize);
    bool remove(const std::string& maLop);
    std::string topClass() const;
    bool empty() const;
    std::size_t size() const;
    std::vector<std::pair<std::string, std::size_t>> snapshot() const;
    void buildHeap(const std::vector<std::pair<std::string, std::size_t>>& entries);

private:
    struct HeapNode {
        std::string maLop;
        std::size_t waitlistSize = 0;
        int* idxPtr = nullptr;
    };

    std::vector<HeapNode> heap_;
    HashTable<int> indexMap_;

    void swapNodes(int i, int j);
    void siftUp(int idx);
    void siftDown(int idx);
};

}  // namespace dsa