#include "core/modules/Waitlist.h"

#include <cassert>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

void testEnqueueFifoAndRejectInvalid() {
    dsa::Waitlist wl;
    assert(wl.empty());
    assert(wl.size() == 0);
    assert(wl.front() == nullptr);
    assert(!wl.contains("23520001"));

    // Từ chối MSSV rỗng
    assert(!wl.enqueue("", "2026-12-19T08:00:00"));
    assert(wl.empty());

    assert(wl.enqueue("23520001", "2026-12-19T08:01:00"));
    assert(wl.enqueue("23520002", "2026-12-19T08:02:00"));
    assert(wl.enqueue("23520003", "2026-12-19T08:03:00"));
    assert(!wl.enqueue("23520002", "2026-12-19T08:04:00"));  // từ chối trùng MSSV

    assert(wl.size() == 3);
    assert(!wl.empty());
    assert(wl.contains("23520001"));
    assert(wl.contains("23520002"));
    assert(wl.contains("23520003"));
    assert(wl.front()->mssv == "23520001");

    std::cout << "[PASS] testEnqueueFifoAndRejectInvalid\n";
}

void testRemoveHeadMiddleTailAndSingle() {
    dsa::Waitlist wl;
    assert(wl.enqueue("SV1", "t1"));
    assert(wl.enqueue("SV2", "t2"));
    assert(wl.enqueue("SV3", "t3"));
    assert(wl.enqueue("SV4", "t4"));

    // Xóa khóa không tồn tại
    assert(!wl.remove("MISSING"));

    // Xóa giữa (SV3)
    assert(wl.remove("SV3"));
    assert(!wl.contains("SV3"));
    assert(!wl.remove("SV3"));  // xóa lại trả false
    auto snap = wl.getWaitingStudents();
    assert(snap.size() == 3 && snap[0].mssv == "SV1" && snap[1].mssv == "SV2" &&
           snap[2].mssv == "SV4");

    // Xóa đầu (SV1)
    assert(wl.remove("SV1"));
    assert(wl.front()->mssv == "SV2");

    // Xóa cuối (SV4)
    assert(wl.remove("SV4"));
    assert(wl.size() == 1 && wl.front()->mssv == "SV2");

    // Xóa phần tử duy nhất cuối cùng (SV2)
    assert(wl.remove("SV2"));
    assert(wl.empty());
    assert(wl.front() == nullptr);
    assert(wl.getWaitingStudents().empty());

    std::cout << "[PASS] testRemoveHeadMiddleTailAndSingle\n";
}

void testPopFrontAndSnapshotSafety() {
    dsa::Waitlist wl;
    assert(wl.enqueue("SV1", "t1"));
    assert(wl.enqueue("SV2", "t2"));
    assert(wl.enqueue("SV3", "t3"));

    // Bản sao snapshot phải giữ đúng thứ tự FIFO và KHÔNG lộ con trỏ prev/next
    const std::vector<dsa::WaitlistNode> snap = wl.getWaitingStudents();
    assert(snap.size() == 3);
    assert(snap[0].mssv == "SV1" && snap[0].prev == nullptr && snap[0].next == nullptr);
    assert(snap[1].mssv == "SV2" && snap[1].prev == nullptr && snap[1].next == nullptr);
    assert(snap[2].mssv == "SV3" && snap[2].prev == nullptr && snap[2].next == nullptr);

    dsa::WaitlistNode out;
    assert(wl.popFront(out) && out.mssv == "SV1" && out.thoiDiemGhiDanh == "t1");
    assert(wl.popFront(out) && out.mssv == "SV2" && out.thoiDiemGhiDanh == "t2");
    assert(wl.popFront(out) && out.mssv == "SV3" && out.thoiDiemGhiDanh == "t3");
    assert(!wl.popFront(out));  // hàng chờ rỗng
    assert(wl.empty());

    std::cout << "[PASS] testPopFrontAndSnapshotSafety\n";
}

void testLargeWaitlistAcrossRehash() {
    dsa::Waitlist wl;
    for (int i = 0; i < 200; ++i) {
        assert(wl.enqueue("MSSV_" + std::to_string(i), "t" + std::to_string(i)));
    }
    assert(wl.size() == 200);

    // Xóa toàn bộ sinh viên ở chỉ số lẻ (HashTable bên trong đã rehash nhiều lần)
    for (int i = 1; i < 200; i += 2) {
        assert(wl.remove("MSSV_" + std::to_string(i)));
        assert(!wl.contains("MSSV_" + std::to_string(i)));
    }
    assert(wl.size() == 100);

    // Các sinh viên chẵn còn lại phải đúng nguyên thứ tự FIFO và vẫn xóa được trong O(1)
    const std::vector<dsa::WaitlistNode> snap = wl.getWaitingStudents();
    assert(snap.size() == 100);
    for (int i = 0; i < 100; ++i) {
        const std::string expected = "MSSV_" + std::to_string(i * 2);
        assert(snap[i].mssv == expected);
        assert(wl.contains(expected));
    }
    for (int i = 0; i < 200; i += 2) {
        assert(wl.remove("MSSV_" + std::to_string(i)));
    }
    assert(wl.empty());

    std::cout << "[PASS] testLargeWaitlistAcrossRehash\n";
}

void testMoveAndClearReuse() {
    dsa::Waitlist wl;
    assert(wl.enqueue("SV1", "t1"));
    assert(wl.enqueue("SV2", "t2"));

    dsa::Waitlist movedCtor(std::move(wl));
    assert(wl.empty());
    assert(wl.enqueue("AFTER_MOVE", "t3"));
    assert(wl.size() == 1 && wl.front()->mssv == "AFTER_MOVE");

    assert(movedCtor.size() == 2 && movedCtor.front()->mssv == "SV1");

    dsa::Waitlist movedAssign;
    assert(movedAssign.enqueue("OLD", "t0"));
    movedAssign = std::move(movedCtor);
    assert(movedCtor.empty());
    assert(!movedAssign.contains("OLD"));
    assert(movedAssign.size() == 2 && movedAssign.front()->mssv == "SV1");

    movedAssign.clear();
    assert(movedAssign.empty());
    assert(movedAssign.front() == nullptr);
    assert(movedAssign.enqueue("REUSE", "t9"));
    assert(movedAssign.size() == 1 && movedAssign.front()->mssv == "REUSE");

    std::cout << "[PASS] testMoveAndClearReuse\n";
}

}  // namespace

int main() {
    testEnqueueFifoAndRejectInvalid();
    testRemoveHeadMiddleTailAndSingle();
    testPopFrontAndSnapshotSafety();
    testLargeWaitlistAcrossRehash();
    testMoveAndClearReuse();
    std::cout << "[PASS] All 5 Waitlist unit tests passed\n";
    return 0;
}
