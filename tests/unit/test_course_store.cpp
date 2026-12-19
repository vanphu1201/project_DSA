#include "core/modules/CourseLookup.h"
#include "core/repositories/CourseStore.h"

#include <cassert>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

dsa::LopHocPhan makeClass(const std::string& maLop, const std::string& maMon, int chiTieu) {
    dsa::LopHocPhan lop;
    lop.maLop = maLop;
    lop.maMon = maMon;
    lop.chiTieu = chiTieu;
    lop.siSo = 0;
    lop.trangThai = dsa::ClassStatus::OPEN;
    return lop;
}

void testInsertFindAndRejectInvalid() {
    dsa::CourseStore store;
    assert(store.empty());
    assert(store.size() == 0);

    // Từ chối mã lớp rỗng
    dsa::LopHocPhan emptyCode = makeClass("", "IT001", 40);
    assert(store.insertClass(emptyCode) == nullptr);
    assert(store.empty());

    // Thêm hợp lệ và kiểm tra từ chối trùng khóa
    dsa::LopHocPhan c1 = makeClass("IT001.O11", "IT001", 50);
    dsa::LopHocPhan* p1 = store.insertClass(c1);
    assert(p1 != nullptr);
    assert(store.insertClass(c1) == nullptr);
    assert(store.size() == 1);
    assert(store.contains("IT001.O11"));
    assert(!store.contains("MISSING"));

    // Cập nhật trực tiếp trên bản ghi gốc qua con trỏ LopHocPhan*
    p1->siSo = 12;
    p1->chiTieu = 55;

    const dsa::CourseStore& cref = store;
    const dsa::LopHocPhan* found = cref.findClass("IT001.O11");
    assert(found == p1);
    assert(found->siSo == 12 && found->chiTieu == 55);
    assert(cref.findClass("MISSING") == nullptr);

    std::cout << "[PASS] testInsertFindAndRejectInvalid\n";
}

void testPointerStabilityAcrossRehash() {
    dsa::CourseStore store;
    std::vector<std::pair<std::string, dsa::LopHocPhan*>> saved;
    saved.reserve(200);

    for (int i = 0; i < 200; ++i) {
        std::string code = "CLS_" + std::to_string(i);
        dsa::LopHocPhan* p = store.insertClass(makeClass(code, "IT001", i + 10));
        assert(p != nullptr);
        saved.emplace_back(code, p);
    }
    assert(store.size() == 200);

    store.reserve(1000);
    for (std::size_t i = 0; i < saved.size(); ++i) {
        dsa::LopHocPhan* after = store.findClass(saved[i].first);
        assert(after == saved[i].second);
        assert(after->chiTieu == static_cast<int>(i) + 10);
    }

    std::cout << "[PASS] testPointerStabilityAcrossRehash\n";
}

void testRemoveAndClearLifecycle() {
    dsa::CourseStore store;
    assert(store.insertClass(makeClass("IT001.O11", "IT001", 40)) != nullptr);
    assert(store.insertClass(makeClass("IT003.O11", "IT003", 50)) != nullptr);
    assert(store.insertClass(makeClass("SE101.O11", "SE101", 60)) != nullptr);

    assert(!store.removeClass("MISSING"));
    assert(store.removeClass("IT003.O11"));
    assert(!store.removeClass("IT003.O11"));  // xóa lại trả false
    assert(store.findClass("IT003.O11") == nullptr);
    assert(store.size() == 2);

    std::size_t visited = 0;
    int totalCap = 0;
    const dsa::CourseStore& cref = store;
    cref.forEach([&visited, &totalCap](const std::string&, const dsa::LopHocPhan* lop) {
        ++visited;
        totalCap += lop->chiTieu;
    });
    assert(visited == 2);
    assert(totalCap == 100);

    store.clear();
    assert(store.empty());
    assert(store.size() == 0);
    assert(store.findClass("IT001.O11") == nullptr);
    assert(store.insertClass(makeClass("IT001.O11", "IT001", 45)) != nullptr);
    assert(store.findClass("IT001.O11")->chiTieu == 45);

    std::cout << "[PASS] testRemoveAndClearLifecycle\n";
}

void testMoveSemantics() {
    dsa::CourseStore store;
    dsa::LopHocPhan* p1 = store.insertClass(makeClass("IT001.O11", "IT001", 40));
    assert(p1 != nullptr);

    dsa::CourseStore movedCtor(std::move(store));
    assert(store.empty());
    assert(store.findClass("IT001.O11") == nullptr);
    assert(movedCtor.findClass("IT001.O11") == p1);

    // Tái sử dụng an toàn kho nguồn sau move
    assert(store.insertClass(makeClass("MA001.O11", "MA001", 30)) != nullptr);
    assert(store.size() == 1);

    dsa::CourseStore movedAssign;
    assert(movedAssign.insertClass(makeClass("OLD.O11", "OLD", 10)) != nullptr);
    movedAssign = std::move(movedCtor);
    assert(movedCtor.empty());
    assert(!movedAssign.contains("OLD.O11"));
    assert(movedAssign.findClass("IT001.O11") == p1);

    std::cout << "[PASS] testMoveSemantics\n";
}

void testCourseLookupStandaloneAndShared() {
    // Chế độ độc lập (ownedStore_ nội bộ)
    dsa::CourseLookup standalone;
    assert(standalone.insertClass(makeClass("IT001.O11", "IT001", 50)));
    assert(!standalone.insertClass(makeClass("IT001.O11", "IT001", 60)));
    assert(standalone.contains("IT001.O11"));
    assert(standalone.size() == 1);
    assert(standalone.removeClass("IT001.O11"));
    assert(standalone.size() == 0);

    // Chế độ dùng chung CourseStore với Core
    dsa::CourseStore sharedStore;
    dsa::CourseLookup lookup(sharedStore);
    lookup.reserve(100);
    assert(lookup.insertClass(makeClass("IT003.O11", "IT003", 45)));
    assert(sharedStore.findClass("IT003.O11") == lookup.findClass("IT003.O11"));
    assert(sharedStore.size() == 1);
    assert(lookup.removeClass("IT003.O11"));
    assert(sharedStore.empty());

    std::cout << "[PASS] testCourseLookupStandaloneAndShared\n";
}

}  // namespace

int main() {
    testInsertFindAndRejectInvalid();
    testPointerStabilityAcrossRehash();
    testRemoveAndClearLifecycle();
    testMoveSemantics();
    testCourseLookupStandaloneAndShared();
    std::cout << "[PASS] All 5 CourseStore & CourseLookup unit tests passed\n";
    return 0;
}
