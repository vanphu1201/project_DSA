#include "core/structures/IndexedMaxHeap.h"

#include <utility>

// Owner: Nguyễn Xuân Đồng (DON-01, DON-02, DON-06)

namespace dsa {

namespace {

bool hasHigherPriority(const std::string& aMaLop, std::size_t aWaitlist,
                       const std::string& bMaLop, std::size_t bWaitlist) {
    if (aWaitlist != bWaitlist) {
        return aWaitlist > bWaitlist;
    }
    return aMaLop < bMaLop;
}

}  // namespace

void IndexedMaxHeap::upsert(const std::string& maLop, std::size_t waitlistSize) {
    if (maLop.empty()) {
        return;
    }
    if (waitlistSize == 0) {
        remove(maLop);
        return;
    }

    int* existing = indexMap_.findValue(maLop);
    if (existing != nullptr) {
        const int idx = *existing;
        const std::size_t oldSize = heap_[idx].waitlistSize;
        heap_[idx].waitlistSize = waitlistSize;

        if (waitlistSize > oldSize) {
            siftUp(idx, "upsert");
        } else if (waitlistSize < oldSize) {
            siftDown(idx, "upsert");
        }
        return;
    }

    const int newIdx = static_cast<int>(heap_.size());
    if (!indexMap_.insert(maLop, newIdx)) {
        return;
    }

    int* ptr = indexMap_.findValue(maLop);
    if (ptr == nullptr) {
        return;
    }

    heap_.push_back(HeapNode{maLop, waitlistSize, ptr});
    siftUp(newIdx, "upsert");
}

bool IndexedMaxHeap::remove(const std::string& maLop) {
    if (maLop.empty()) {
        return false;
    }

    int* ptr = indexMap_.findValue(maLop);
    if (ptr == nullptr) {
        return false;
    }

    const int idx = *ptr;
    const int lastIdx = static_cast<int>(heap_.size()) - 1;

    if (idx != lastIdx) {
        recordTrace("remove", "swapRemove", idx, lastIdx);
        swapNodes(idx, lastIdx);
    }

    heap_[lastIdx].idxPtr = nullptr;
    heap_.pop_back();
    indexMap_.remove(maLop);

    if (idx < static_cast<int>(heap_.size())) {
        if (idx > 0) {
            const int parent = (idx - 1) / 2;
            if (hasHigherPriority(heap_[idx].maLop, heap_[idx].waitlistSize,
                                  heap_[parent].maLop, heap_[parent].waitlistSize)) {
                siftUp(idx, "remove");
                return true;
            }
        }
        siftDown(idx, "remove");
    }

    return true;
}

void IndexedMaxHeap::buildHeap(
    const std::vector<std::pair<std::string, std::size_t>>& entries) {
    heap_.clear();
    indexMap_.clear();

    if (entries.empty()) {
        return;
    }

    heap_.reserve(entries.size());
    indexMap_.reserve(entries.size());

    for (const auto& [maLop, waitlistSize] : entries) {
        if (maLop.empty()) {
            continue;
        }

        int* existing = indexMap_.findValue(maLop);
        if (existing != nullptr) {
            if (waitlistSize == 0) {
                const int idx = *existing;
                const int lastIdx = static_cast<int>(heap_.size()) - 1;
                if (idx != lastIdx) {
                    recordTrace("buildHeap", "swapRemove", idx, lastIdx);
                    swapNodes(idx, lastIdx);
                }
                heap_[lastIdx].idxPtr = nullptr;
                heap_.pop_back();
                indexMap_.remove(maLop);
            } else {
                heap_[*existing].waitlistSize = waitlistSize;
            }
            continue;
        }

        if (waitlistSize == 0) {
            continue;
        }

        const int newIdx = static_cast<int>(heap_.size());
        if (!indexMap_.insert(maLop, newIdx)) {
            continue;
        }
        int* ptr = indexMap_.findValue(maLop);
        if (ptr == nullptr) {
            continue;
        }
        heap_.push_back(HeapNode{maLop, waitlistSize, ptr});
    }

    // Floyd Build-Heap: O(M), gọi swapNodes nên idxPtr luôn đồng bộ
    const int n = static_cast<int>(heap_.size());
    for (int i = n / 2 - 1; i >= 0; --i) {
        siftDown(i, "buildHeap");
    }
}

std::string IndexedMaxHeap::topClass() const {
    if (heap_.empty()) {
        return {};
    }
    return heap_.front().maLop;
}

bool IndexedMaxHeap::empty() const {
    return heap_.empty();
}

std::size_t IndexedMaxHeap::size() const {
    return heap_.size();
}

std::vector<std::pair<std::string, std::size_t>> IndexedMaxHeap::snapshot() const {
    std::vector<std::pair<std::string, std::size_t>> out;
    out.reserve(heap_.size());
    for (const auto& node : heap_) {
        out.emplace_back(node.maLop, node.waitlistSize);
    }
    return out;
}

std::vector<HeapSnapshotEntry> IndexedMaxHeap::detailedSnapshot() const {
    std::vector<HeapSnapshotEntry> out;
    out.reserve(heap_.size());
    for (std::size_t i = 0; i < heap_.size(); ++i) {
        const auto& node = heap_[i];
        const int* mapped = indexMap_.findValue(node.maLop);
        out.push_back(HeapSnapshotEntry{
            static_cast<int>(i),
            node.maLop,
            node.waitlistSize,
            mapped != nullptr ? *mapped : -1
        });
    }
    return out;
}

void IndexedMaxHeap::setTraceEnabled(bool enabled) {
    traceEnabled_ = enabled;
}

bool IndexedMaxHeap::isTraceEnabled() const {
    return traceEnabled_;
}

const std::vector<HeapSiftEvent>& IndexedMaxHeap::siftTrace() const {
    return siftTrace_;
}

void IndexedMaxHeap::clearSiftTrace() {
    siftTrace_.clear();
}

void IndexedMaxHeap::recordTrace(const char* op, const char* direction, int fromIdx, int toIdx) {
    if (!traceEnabled_) {
        return;
    }
    siftTrace_.push_back(HeapSiftEvent{
        op != nullptr ? op : "",
        direction != nullptr ? direction : "",
        fromIdx,
        toIdx,
        heap_[fromIdx].maLop,
        heap_[toIdx].maLop
    });
}

void IndexedMaxHeap::swapNodes(int i, int j) {
    if (i == j) {
        return;
    }
    std::swap(heap_[i], heap_[j]);
    *heap_[i].idxPtr = i;
    *heap_[j].idxPtr = j;
}

void IndexedMaxHeap::siftUp(int idx, const char* op) {
    while (idx > 0) {
        const int parent = (idx - 1) / 2;
        if (!hasHigherPriority(heap_[idx].maLop, heap_[idx].waitlistSize,
                               heap_[parent].maLop, heap_[parent].waitlistSize)) {
            break;
        }
        recordTrace(op, "siftUp", idx, parent);
        swapNodes(idx, parent);
        idx = parent;
    }
}

void IndexedMaxHeap::siftDown(int idx, const char* op) {
    const int n = static_cast<int>(heap_.size());
    while (true) {
        const int left = 2 * idx + 1;
        const int right = 2 * idx + 2;
        int best = idx;

        if (left < n && hasHigherPriority(heap_[left].maLop, heap_[left].waitlistSize,
                                          heap_[best].maLop, heap_[best].waitlistSize)) {
            best = left;
        }
        if (right < n && hasHigherPriority(heap_[right].maLop, heap_[right].waitlistSize,
                                           heap_[best].maLop, heap_[best].waitlistSize)) {
            best = right;
        }
        if (best == idx) {
            break;
        }

        recordTrace(op, "siftDown", idx, best);
        swapNodes(idx, best);
        idx = best;
    }
}

}  // namespace dsa