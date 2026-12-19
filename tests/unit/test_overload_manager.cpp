#include "core/modules/OverloadManager.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {

using Entry = std::pair<std::string, std::size_t>;

bool hasHigherPriority(const Entry& a, const Entry& b) {
    if (a.second != b.second) {
        return a.second > b.second;
    }
    return a.first < b.first;
}

void testBasicAndEdgeCases() {
    dsa::OverloadManager mgr;
    assert(mgr.getMostOverloaded().empty());
    assert(!mgr.removeClass("IT001.L1"));
    assert(mgr.getActiveWaitlistClasses(0).empty());
    assert(mgr.getActiveWaitlistClasses(5).empty());

    // Khoa rong bi bo qua
    mgr.upsertOrUpdate("", 10);
    assert(mgr.getMostOverloaded().empty());
    assert(mgr.getActiveWaitlistClasses(5).empty());

    // Them du lieu co dong hang
    mgr.upsertOrUpdate("IT003.L1", 5);
    mgr.upsertOrUpdate("IT001.L1", 5);
    mgr.upsertOrUpdate("IT002.L1", 5);
    mgr.upsertOrUpdate("IT004.L1", 8);
    mgr.upsertOrUpdate("IT005.L1", 2);

    assert(mgr.getMostOverloaded() == "IT004.L1");

    // limit == 0 tra rong (theo quy uoc OverloadManager.cpp hien tai)
    assert(mgr.getActiveWaitlistClasses(0).empty());

    // limit == 1
    const auto top1 = mgr.getActiveWaitlistClasses(1);
    assert(top1.size() == 1);
    assert(top1[0] == (Entry{"IT004.L1", 8}));

    // limit < size: kiem tra dung tie-break
    const auto top3 = mgr.getActiveWaitlistClasses(3);
    assert(top3.size() == 3);
    assert(top3[0] == (Entry{"IT004.L1", 8}));
    assert(top3[1] == (Entry{"IT001.L1", 5}));
    assert(top3[2] == (Entry{"IT002.L1", 5}));

    // limit > size: tra du 5 phan tu da sap xep
    auto all = mgr.getActiveWaitlistClasses(50);
    assert(all.size() == 5);
    assert(all[3] == (Entry{"IT003.L1", 5}));
    assert(all[4] == (Entry{"IT005.L1", 2}));

    // Sua vector snapshot tra ve khong anh huong Heap ben trong
    all.clear();
    assert(mgr.getMostOverloaded() == "IT004.L1");
    assert(mgr.getActiveWaitlistClasses(50).size() == 5);

    // waitlistSize == 0 tu loai lop khoi Heap
    mgr.upsertOrUpdate("IT004.L1", 0);
    assert(mgr.getMostOverloaded() == "IT001.L1");
    assert(!mgr.removeClass("IT004.L1"));

    // Giam va xoa, sau do them lai
    mgr.upsertOrUpdate("IT001.L1", 1);
    assert(mgr.getMostOverloaded() == "IT002.L1");
    assert(mgr.removeClass("IT002.L1"));
    assert(mgr.getMostOverloaded() == "IT003.L1");
    mgr.upsertOrUpdate("IT002.L1", 9);
    assert(mgr.getMostOverloaded() == "IT002.L1");
}

void testStressTopK() {
    dsa::OverloadManager mgr;
    std::map<std::string, std::size_t> oracle;
    std::mt19937 rng(20261219);
    std::uniform_int_distribution<std::size_t> valDist(1, 500);

    for (int i = 0; i < 2000; ++i) {
        const std::string id = "CS." + std::to_string(i);
        const std::size_t w = valDist(rng);
        mgr.upsertOrUpdate(id, w);
        oracle[id] = w;
    }

    // Cap nhat & xoa mot vai lop de kiem tra sau rehash
    mgr.upsertOrUpdate("CS.10", 999);
    oracle["CS.10"] = 999;
    mgr.upsertOrUpdate("CS.20", 999);
    oracle["CS.20"] = 999;
    mgr.upsertOrUpdate("CS.5", 0);
    oracle.erase("CS.5");
    assert(mgr.removeClass("CS.100"));
    oracle.erase("CS.100");

    std::vector<Entry> expected;
    expected.reserve(oracle.size());
    for (const auto& kv : oracle) {
        expected.emplace_back(kv.first, kv.second);
    }
    std::sort(expected.begin(), expected.end(), hasHigherPriority);

    const auto gotTop20 = mgr.getActiveWaitlistClasses(20);
    assert(gotTop20.size() == 20);
    for (std::size_t i = 0; i < 20; ++i) {
        assert(gotTop20[i] == expected[i]);
    }
    assert(mgr.getMostOverloaded() == expected[0].first);
}

}  // namespace

int main() {
    testBasicAndEdgeCases();
    testStressTopK();
    std::cout << "[PASS] test_overload_manager\n";
    return 0;
}