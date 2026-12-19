#include <cassert>
#include <string>
#include "core/structures/IndexedMaxHeap.h"

int main() {
    dsa::IndexedMaxHeap heap;

    // 1. Heap rỗng
    assert(heap.empty());
    assert(heap.size() == 0);
    assert(heap.topClass().empty());
    assert(!heap.remove("IT001"));

    // 2. Thêm mới & đồng hạng (MaLop nhỏ hơn ưu tiên)
    heap.upsert("IT003", 5);
    heap.upsert("IT002", 5);
    heap.upsert("IT001", 5);
    assert(heap.size() == 3);
    assert(heap.topClass() == "IT001");

    // 3. Tăng / giảm ưu tiên
    heap.upsert("IT003", 10);
    assert(heap.topClass() == "IT003");
    heap.upsert("IT003", 2);
    assert(heap.topClass() == "IT001");

    // 4. waitlistSize == 0 tự loại khỏi Heap
    heap.upsert("IT001", 0);
    assert(heap.size() == 2);
    assert(heap.topClass() == "IT002");

    // 5. Xóa phần tử cuối, giữa, đầu & thêm lại sau khi xóa
    assert(heap.remove("IT003"));
    assert(heap.size() == 1);
    assert(heap.remove("IT002"));
    assert(heap.empty());
    heap.upsert("IT002", 7);
    assert(heap.topClass() == "IT002");
    assert(heap.remove("IT002"));

    // 6. Kiểm tra ổn định idxPtr khi HashTable rehash nhiều lần
    for (int i = 0; i < 2000; ++i) {
        heap.upsert("L" + std::to_string(i), static_cast<std::size_t>(i % 50) + 1);
    }
    assert(heap.size() == 2000);
    heap.upsert("L5", 999);
    assert(heap.topClass() == "L5");
    heap.upsert("L5", 0);
    assert(heap.size() == 1999);
    assert(heap.topClass() != "L5");

    return 0;
}