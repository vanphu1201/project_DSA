#include "core/structures/IndexedMaxHeap.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

using HeapEntry = std::pair<std::string, std::size_t>;

bool hasHigherPriority(const HeapEntry& a, const HeapEntry& b) {
    if (a.second != b.second) {
        return a.second > b.second;
    }
    return a.first < b.first;
}

void assertHeapInvariants(const dsa::IndexedMaxHeap& heap) {
    const auto snap = heap.snapshot();
    assert(snap.size() == heap.size());
    assert(heap.empty() == snap.empty());

    if (snap.empty()) {
        assert(heap.topClass().empty());
        return;
    }

    assert(heap.topClass() == snap[0].first);

    std::unordered_set<std::string> seen;
    seen.reserve(snap.size());
    for (const auto& entry : snap) {
        assert(!entry.first.empty());
        assert(entry.second > 0);
        assert(seen.insert(entry.first).second);
    }

    const std::size_t n = snap.size();
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t left = 2 * i + 1;
        const std::size_t right = 2 * i + 2;
        if (left < n) {
            assert(!hasHigherPriority(snap[left], snap[i]));
        }
        if (right < n) {
            assert(!hasHigherPriority(snap[right], snap[i]));
        }
    }
}

std::string oracleTopClass(const std::map<std::string, std::size_t>& oracle) {
    if (oracle.empty()) {
        return {};
    }
    HeapEntry best = {oracle.begin()->first, oracle.begin()->second};
    for (const auto& kv : oracle) {
        HeapEntry cur = {kv.first, kv.second};
        if (hasHigherPriority(cur, best)) {
            best = cur;
        }
    }
    return best.first;
}

void testEmptyAndInvalidKey() {
    dsa::IndexedMaxHeap heap;
    assert(heap.empty());
    assert(heap.size() == 0);
    assert(heap.topClass().empty());
    assert(heap.snapshot().empty());
    assert(!heap.remove("IT001"));
    assert(!heap.remove(""));

    // Can da them `if (maLop.empty()) return;` o dau IndexedMaxHeap::upsert (Buoc 1)
    heap.upsert("", 5);
    assert(heap.empty());
    assertHeapInvariants(heap);
}

void testPriorityTieBreakAndZeroRemoval() {
    dsa::IndexedMaxHeap heap;

    heap.upsert("IT003", 5);
    heap.upsert("IT002", 5);
    heap.upsert("IT001", 5);
    assert(heap.size() == 3);
    assert(heap.topClass() == "IT001");
    assertHeapInvariants(heap);

    // Tang, giu nguyen, giam uu tien
    heap.upsert("IT003", 10);
    assert(heap.topClass() == "IT003");
    assertHeapInvariants(heap);

    heap.upsert("IT003", 10);
    assert(heap.topClass() == "IT003");
    assertHeapInvariants(heap);

    heap.upsert("IT003", 2);
    assert(heap.topClass() == "IT001");
    assertHeapInvariants(heap);

    // waitlistSize == 0: loai bo neu dang co, bo qua neu chua co
    heap.upsert("MISSING", 0);
    assert(heap.size() == 3);
    heap.upsert("IT001", 0);
    assert(heap.size() == 2);
    assert(heap.topClass() == "IT002");
    assert(!heap.remove("IT001"));
    assertHeapInvariants(heap);
}

void testRemoveTriggersSiftUpAndDrainOrder() {
    // Cay ban dau: [A(100), B(50), C(90), D(10), E(10), F(80), G(70)]
    // Xoa D(idx=3): doi voi G(idx=6), G(70) > parent B(50) -> bat buoc siftUp
    dsa::IndexedMaxHeap heap;
    heap.upsert("A", 100);
    heap.upsert("B", 50);
    heap.upsert("C", 90);
    heap.upsert("D", 10);
    heap.upsert("E", 10);
    heap.upsert("F", 80);
    heap.upsert("G", 70);
    assertHeapInvariants(heap);

    assert(heap.remove("D"));
    assert(heap.size() == 6);
    assertHeapInvariants(heap);
    const auto snap = heap.snapshot();
    assert(snap[1].first == "G");
    assert(snap[3].first == "B");

    // Xoa dau, xoa cuoi, xoa het roi them lai
    assert(heap.remove("A"));
    assert(heap.topClass() == "C");
    assertHeapInvariants(heap);

    assert(heap.remove("E"));
    assertHeapInvariants(heap);

    std::vector<HeapEntry> expected = heap.snapshot();
    std::sort(expected.begin(), expected.end(), hasHigherPriority);

    for (const auto& entry : expected) {
        assert(heap.topClass() == entry.first);
        assert(heap.remove(entry.first));
        assertHeapInvariants(heap);
    }
    assert(heap.empty());

    heap.upsert("G", 15);
    assert(heap.size() == 1);
    assert(heap.topClass() == "G");
    assertHeapInvariants(heap);
}

void testRehashStressAgainstOracle() {
    dsa::IndexedMaxHeap heap;
    std::map<std::string, std::size_t> oracle;
    std::mt19937 rng(20261219);
    std::uniform_int_distribution<int> keyDist(0, 2499);
    std::uniform_int_distribution<std::size_t> valDist(1, 200);
    std::uniform_int_distribution<int> opDist(0, 99);

    // Tao 2500 khoa de ep HashTable rehash nhieu lan (16 -> 4096+ buckets)
    for (int i = 0; i < 2500; ++i) {
        const std::string key = "L" + std::to_string(i);
        const std::size_t val = valDist(rng);
        heap.upsert(key, val);
        oracle[key] = val;
    }
    assert(heap.size() == oracle.size());
    assertHeapInvariants(heap);

    // 4000 thao tac hon hop: insert/increase/decrease/zero-out/remove/re-insert
    for (int step = 0; step < 4000; ++step) {
        const std::string key = "L" + std::to_string(keyDist(rng));
        const int op = opDist(rng);

        if (op < 55) {
            const std::size_t val = valDist(rng);
            heap.upsert(key, val);
            oracle[key] = val;
        } else if (op < 75) {
            heap.upsert(key, 0);
            oracle.erase(key);
        } else {
            const bool expectedRemoved = (oracle.erase(key) > 0);
            assert(heap.remove(key) == expectedRemoved);
        }

        if (step % 200 == 0) {
            assert(heap.size() == oracle.size());
            assert(heap.topClass() == oracleTopClass(oracle));
            assertHeapInvariants(heap);
        }
    }

    assert(heap.size() == oracle.size());
    assertHeapInvariants(heap);

    // Rut toan bo va so khop tuyet doi thu tu voi oracle
    std::vector<HeapEntry> expected;
    expected.reserve(oracle.size());
    for (const auto& kv : oracle) {
        expected.emplace_back(kv.first, kv.second);
    }
    std::sort(expected.begin(), expected.end(), hasHigherPriority);

    for (const auto& entry : expected) {
        assert(heap.topClass() == entry.first);
        assert(heap.remove(entry.first));
    }
    assert(heap.empty());
}

}  // namespace

int main() {
    testEmptyAndInvalidKey();
    testPriorityTieBreakAndZeroRemoval();
    testRemoveTriggersSiftUpAndDrainOrder();
    testRehashStressAgainstOracle();
    std::cout << "[PASS] test_IndexedMaxHeap\n";
    return 0;
}