#include "core/models/Types.h"
#include "core/modules/PrefixSearch.h"
#include "core/structures/Trie.h"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using dsa::ClassStatus;
using dsa::LopHocPhan;
using dsa::PrefixSearch;
using dsa::Trie;

static LopHocPhan makeLop(const std::string& maLop,
                          const std::string& maMon,
                          int siSo,
                          int chiTieu,
                          ClassStatus status = ClassStatus::OPEN) {
    LopHocPhan lop;
    lop.maLop = maLop;
    lop.maMon = maMon;
    lop.siSo = siSo;
    lop.chiTieu = chiTieu;
    lop.trangThai = status;
    return lop;
}

int main() {
    LopHocPhan l1 = makeLop("CS101-02", "CS101", 10, 50, ClassStatus::OPEN);
    LopHocPhan l2 = makeLop("CS101-01", "CS101", 20, 50, ClassStatus::OPEN);
    LopHocPhan l3 = makeLop("CS101-03", "CS101", 50, 50, ClassStatus::OPEN);   // Đầy
    LopHocPhan l4 = makeLop("CS102-01", "CS102", 5, 40, ClassStatus::CLOSED);  // Đã đóng
    LopHocPhan l5 = makeLop("MA101-01", "MA101", 1, 30, ClassStatus::OPEN);

    Trie trie;

    // 1. Chèn và kiểm tra từ chối nullptr / trùng mã
    assert(!trie.insert("CS101-00", nullptr));
    assert(trie.insert(l1.maLop, &l1));
    assert(trie.insert(l2.maLop, &l2));
    assert(trie.insert(l3.maLop, &l3));
    assert(trie.insert(l4.maLop, &l4));
    assert(trie.insert(l5.maLop, &l5));
    assert(!trie.insert("cs101-01", &l2));  // Trùng sau chuẩn hóa
    assert(trie.size() == 5);
    assert(trie.availableCount() == 3);     // l1, l2, l5 khả dụng

    // 2. Tìm kiếm tiền tố rỗng, không tồn tại và limit = 0
    assert(trie.searchPrefix("", 5).empty());
    assert(trie.searchPrefix("   ", 5).empty());
    assert(trie.searchPrefix("ZZ", 5).empty());
    assert(trie.searchPrefix("CS", 0).empty());

    // 3. Kiểm tra thứ tự từ điển, bỏ qua lớp đầy/đóng và chuẩn hóa chữ thường
    std::vector<LopHocPhan*> res = trie.searchPrefix(" cs101 ", 10);
    assert(res.size() == 2);
    assert(res[0]->maLop == "CS101-01");
    assert(res[1]->maLop == "CS101-02");

    // 4. Giới hạn K
    std::vector<LopHocPhan*> resLimit = trie.searchPrefix("CS", 1);
    assert(resLimit.size() == 1);
    assert(resLimit[0]->maLop == "CS101-01");

    // 5. Cập nhật trạng thái khả dụng: OPEN đầy -> còn chỗ (+1), OPEN còn chỗ -> CLOSED (-1)
    l3.siSo = 49;
    trie.updateAvailability(l3.maLop);
    assert(trie.availableCount() == 4);
    res = trie.searchPrefix("CS101", 10);
    assert(res.size() == 3);
    assert(res[2]->maLop == "CS101-03");

    l1.trangThai = ClassStatus::CLOSED;
    trie.updateAvailability(l1.maLop);
    assert(trie.availableCount() == 3);
    res = trie.searchPrefix("CS101", 10);
    assert(res.size() == 2);
    assert(res[0]->maLop == "CS101-01");
    assert(res[1]->maLop == "CS101-03");

    // 6. Xóa lớp không ảnh hưởng lớp khác chung tiền tố và không delete con trỏ gốc
    assert(!trie.remove("NO-SUCH-CLASS"));
    assert(trie.remove("cs101-01"));
    assert(trie.size() == 4);
    assert(trie.availableCount() == 2);  // l3, l5 còn khả dụng
    assert(l2.maLop == "CS101-01");      // Con trỏ gốc vẫn sống bình thường

    // 7. Kiểm tra PrefixSearch wrapper
    PrefixSearch ps;
    assert(!ps.insert(nullptr));
    assert(ps.insert(&l3));
    assert(ps.insert(&l5));
    auto psRes = ps.searchPrefix("cs", 5);
    assert(psRes.size() == 1);
    assert(psRes[0]->maLop == "CS101-03");
    l3.siSo = l3.chiTieu;  // Đầy
    ps.updateAvailability(l3.maLop);
    assert(ps.searchPrefix("cs", 5).empty());
    assert(ps.remove(l3.maLop));

    std::cout << "[PASS] All Trie & PrefixSearch unit tests passed.\n";
    return 0;
}