#include "core/models/Types.h"
#include "core/structures/HashTable.h"

#include <cassert>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

void testEmptyAndBasicInsertFind() {
    dsa::HashTable<int> ht;
    assert(ht.empty());
    assert(ht.size() == 0);
    assert(ht.bucketCount() == 16);
    assert(!ht.contains("IT001.O11"));
    assert(ht.findValue("IT001.O11") == nullptr);

    assert(ht.insert("IT001.O11", 40));
    assert(ht.insert("IT003.O11", 60));
    assert(!ht.empty());
    assert(ht.size() == 2);
    assert(ht.contains("IT001.O11"));
    assert(ht.contains("IT003.O11"));

    int* valPtr = ht.findValue("IT001.O11");
    assert(valPtr != nullptr && *valPtr == 40);
    *valPtr = 45;  // cập nhật trực tiếp qua con trỏ V*

    const dsa::HashTable<int>& constRef = ht;
    const int* constPtr = constRef.findValue("IT001.O11");
    assert(constPtr != nullptr && *constPtr == 45);
    assert(constRef.findValue("MISSING") == nullptr);

    std::cout << "[PASS] testEmptyAndBasicInsertFind\n";
}

void testDuplicateKeyRejected() {
    dsa::HashTable<int> ht;
    assert(ht.insert("IT001.O11", 10));
    assert(!ht.insert("IT001.O11", 99));  // từ chối khóa trùng
    assert(ht.size() == 1);

    int* valPtr = ht.findValue("IT001.O11");
    assert(valPtr != nullptr && *valPtr == 10);  // giữ nguyên giá trị cũ

    std::cout << "[PASS] testDuplicateKeyRejected\n";
}

void testPointerStabilityAcrossRehashAndReserve() {
    dsa::HashTable<int> ht;
    std::vector<std::pair<std::string, int*>> savedPtrs;
    savedPtrs.reserve(200);

    for (int i = 0; i < 200; ++i) {
        std::string key = "CLS_" + std::to_string(i);
        assert(ht.insert(key, i * 5));
        int* ptr = ht.findValue(key);
        assert(ptr != nullptr && *ptr == i * 5);
        savedPtrs.emplace_back(key, ptr);
    }
    assert(ht.size() == 200);
    assert(ht.bucketCount() > 16);  // đã tự động rehash nhiều lần

    ht.reserve(1000);
    assert(ht.bucketCount() >= 1000);

    // Mọi con trỏ V* đã lưu phải giữ nguyên địa chỉ và giá trị sau rehash/reserve
    for (std::size_t i = 0; i < savedPtrs.size(); ++i) {
        int* after = ht.findValue(savedPtrs[i].first);
        assert(after == savedPtrs[i].second);
        assert(*after == static_cast<int>(i) * 5);
    }

    std::cout << "[PASS] testPointerStabilityAcrossRehashAndReserve\n";
}

void testCollisionAndRemove() {
    // Khởi tạo 16 bucket, chèn 12 khóa (12 <= 16 * 0.75) để không rehash
    dsa::HashTable<int> small(16);
    for (int i = 0; i < 12; ++i) {
        assert(small.insert("K" + std::to_string(i), i));
    }
    assert(small.bucketCount() == 16);
    assert(small.size() == 12);
    assert(!small.remove("NON_EXISTENT"));

    // Xóa một nửa khóa và kiểm tra các khóa còn lại không bị mất liên kết
    for (int i = 0; i < 12; i += 2) {
        assert(small.remove("K" + std::to_string(i)));
        assert(!small.contains("K" + std::to_string(i)));
        assert(!small.remove("K" + std::to_string(i)));  // xóa lại trả false
    }
    assert(small.size() == 6);
    for (int i = 1; i < 12; i += 2) {
        int* val = small.findValue("K" + std::to_string(i));
        assert(val != nullptr && *val == i);
    }

    // Kiểm tra thêm ở quy mô 64 khóa để phủ xóa đầu/giữa/cuối nhiều bucket có va chạm
    dsa::HashTable<int> ht;
    for (int i = 0; i < 64; ++i) {
        assert(ht.insert("IT" + std::to_string(100 + i), i));
    }
    for (int i = 0; i < 64; i += 2) {
        assert(ht.remove("IT" + std::to_string(100 + i)));
        assert(ht.findValue("IT" + std::to_string(100 + i)) == nullptr);
    }
    assert(ht.size() == 32);
    for (int i = 1; i < 64; i += 2) {
        int* val = ht.findValue("IT" + std::to_string(100 + i));
        assert(val != nullptr && *val == i);
    }

    std::cout << "[PASS] testCollisionAndRemove\n";
}

void testMoveAndClearSafety() {
    dsa::HashTable<int> ht;
    assert(ht.insert("IT001.O11", 11));
    assert(ht.insert("IT001.O12", 12));
    int* p11 = ht.findValue("IT001.O11");
    assert(p11 != nullptr);

    // Move constructor giữ nguyên con trỏ V* và làm rỗng bảng nguồn an toàn
    dsa::HashTable<int> movedCtor(std::move(ht));
    assert(ht.empty());
    assert(ht.findValue("IT001.O11") == nullptr);
    assert(!ht.remove("IT001.O11"));
    assert(ht.insert("AFTER_MOVE", 7));  // dùng lại sau khi bị move không bị lỗi % 0
    assert(*ht.findValue("AFTER_MOVE") == 7);

    assert(movedCtor.size() == 2);
    assert(movedCtor.findValue("IT001.O11") == p11);

    // Move assignment
    dsa::HashTable<int> movedAssign;
    assert(movedAssign.insert("OLD", 1));
    movedAssign = std::move(movedCtor);
    assert(movedCtor.empty());
    assert(!movedAssign.contains("OLD"));
    assert(movedAssign.size() == 2);
    assert(movedAssign.findValue("IT001.O11") == p11);

    // clear() và tái sử dụng
    movedAssign.clear();
    assert(movedAssign.empty());
    assert(movedAssign.size() == 0);
    assert(movedAssign.findValue("IT001.O11") == nullptr);
    assert(movedAssign.insert("REUSE", 123));
    assert(*movedAssign.findValue("REUSE") == 123);

    std::cout << "[PASS] testMoveAndClearSafety\n";
}

void testPointerValueAndForEach() {
    dsa::LopHocPhan c1;
    c1.maLop = "IT001.O11";
    c1.chiTieu = 50;

    dsa::LopHocPhan c2;
    c2.maLop = "IT003.O11";
    c2.chiTieu = 40;

    dsa::HashTable<dsa::LopHocPhan*> table;
    assert(table.insert(c1.maLop, &c1));
    assert(table.insert(c2.maLop, &c2));

    dsa::LopHocPhan** found = table.findValue("IT001.O11");
    assert(found != nullptr && *found == &c1);

    int visited = 0;
    int totalCapacity = 0;
    table.forEach([&visited, &totalCapacity](const std::string&, dsa::LopHocPhan* const& lop) {
        ++visited;
        totalCapacity += lop->chiTieu;
    });
    assert(visited == 2);
    assert(totalCapacity == 90);

    // clear() chỉ xóa vỏ Node, KHÔNG delete đối tượng LopHocPhan gốc mà V trỏ tới
    table.clear();
    assert(table.empty());
    assert(c1.maLop == "IT001.O11" && c1.chiTieu == 50);
    assert(c2.maLop == "IT003.O11" && c2.chiTieu == 40);

    std::cout << "[PASS] testPointerValueAndForEach\n";
}

}  // namespace

int main() {
    testEmptyAndBasicInsertFind();
    testDuplicateKeyRejected();
    testPointerStabilityAcrossRehashAndReserve();
    testCollisionAndRemove();
    testMoveAndClearSafety();
    testPointerValueAndForEach();
    std::cout << "[PASS] All 6 HashTable unit tests passed\n";
    return 0;
}
