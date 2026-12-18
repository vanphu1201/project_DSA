#include "core/models/Types.hpp"
#include "core/structures/HashTable.hpp"

#include <cassert>
#include <iostream>

int main() {
    dsa::LopHocPhan lop;
    assert(lop.trangThai == dsa::ClassStatus::OPEN);
    assert(lop.siSo == 0);
    assert(lop.chiTieu == 0);
    assert(lop.waitlistSize == 0);

    dsa::HoSoSinhVien sv;
    assert(sv.tongTinChi == 0);
    assert(sv.tkb.size() == 7);

    dsa::HashTable<int> table;
    assert(table.size() == 0);
    assert(!table.contains("IT001.O11"));

    std::cout << "[PASS] Unit smoke test passed\n";
    return 0;
}
