#pragma once

// Owner: Nguyễn Xuân Đồng (DON-01, DON-02, DON-06)

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/structures/HashTable.h"

namespace dsa {

struct HeapSnapshotEntry {
    int index = -1;
    std::string maLop;
    std::size_t waitlistSize = 0;
    int mappedIndex = -1;  // giá trị int trong indexMap_, không lộ con trỏ thô
};

struct HeapSiftEvent {
    std::string operation;  // "upsert", "remove", "buildHeap"
    std::string direction;  // "siftUp", "siftDown", "swapRemove"
    int fromIndex = -1;
    int toIndex = -1;
    std::string fromMaLop;
    std::string toMaLop;
};

class IndexedMaxHeap {
public:
    void upsert(const std::string& maLop, std::size_t waitlistSize);
    bool remove(const std::string& maLop);
    void buildHeap(const std::vector<std::pair<std::string, std::size_t>>& entries);

    std::string topClass() const;
    bool empty() const;
    std::size_t size() const;

    std::vector<std::pair<std::string, std::size_t>> snapshot() const;
    std::vector<HeapSnapshotEntry> detailedSnapshot() const;

    void setTraceEnabled(bool enabled);
    bool isTraceEnabled() const;
    const std::vector<HeapSiftEvent>& siftTrace() const;
    void clearSiftTrace();

private:
    struct HeapNode {
        std::string maLop;
        std::size_t waitlistSize = 0;
        int* idxPtr = nullptr;
    };

    std::vector<HeapNode> heap_;
    HashTable<int> indexMap_;
    bool traceEnabled_ = false;
    std::vector<HeapSiftEvent> siftTrace_;

    void recordTrace(const char* op, const char* direction, int fromIdx, int toIdx);
    void swapNodes(int i, int j);
    void siftUp(int idx, const char* op);
    void siftDown(int idx, const char* op);
};

}  // namespace dsa