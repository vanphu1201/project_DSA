#include "core/coordinator/RegistrationSystem.h"
#include "core/models/Types.h"
#include "core/modules/OverloadManager.h"
#include "core/modules/Waitlist.h"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

struct TestEnv {
    dsa::RegistrationSystem sys;
    dsa::OverloadManager overload;
    std::unordered_map<std::string, dsa::HoSoSinhVien> students;
    std::unordered_set<std::string> blockedPairs;  // "MSSV|MaLop"

    std::unordered_map<std::string, int> overloadUpdateCalls;
    std::unordered_map<std::string, int> overloadRemoveCalls;
    std::unordered_map<std::string, int> availabilityCalls;

    void resetCounters() {
        overloadUpdateCalls.clear();
        overloadRemoveCalls.clear();
        availabilityCalls.clear();
    }

    void bindHooks() {
        dsa::CoreHooks hooks;
        hooks.findStudent = [this](const std::string& mssv) -> dsa::HoSoSinhVien* {
            const auto it = students.find(mssv);
            return it == students.end() ? nullptr : &it->second;
        };
        hooks.checkEligibility = [this](const dsa::HoSoSinhVien& sv,
                                        const dsa::LopHocPhan& lop,
                                        bool checkCapacity) -> dsa::OperationResult {
            if (checkCapacity && lop.siSo >= lop.chiTieu) {
                return {false, "CLASS_FULL", "Class full"};
            }
            if (blockedPairs.count(sv.mssv + "|" + lop.maLop) > 0) {
                return {false, "MOCK_INELIGIBLE", "Blocked by mock YC2"};
            }
            return {true, "OK", "OK"};
        };
        hooks.addSchedule = [](dsa::HoSoSinhVien&, const std::vector<dsa::KhungGioHoc>&) {
            return true;
        };
        hooks.removeSchedule = [](dsa::HoSoSinhVien&, const std::vector<dsa::KhungGioHoc>&) {
            return true;
        };
        hooks.onOverloadUpdate = [this](const std::string& maLop, std::size_t waitlistSize) {
            ++overloadUpdateCalls[maLop];
            overload.upsertOrUpdate(maLop, waitlistSize);
        };
        hooks.onOverloadRemove = [this](const std::string& maLop) {
            ++overloadRemoveCalls[maLop];
            return overload.removeClass(maLop);
        };
        hooks.onAvailabilityUpdate = [this](const std::string& maLop) {
            ++availabilityCalls[maLop];
        };
        sys.setHooks(std::move(hooks));
    }

    void addStudent(const std::string& mssv) {
        dsa::HoSoSinhVien sv;
        sv.mssv = mssv;
        sv.gioiHanTinChi = 24;
        students[mssv] = sv;
    }

    dsa::LopHocPhan* addClass(const std::string& maLop,
                              const std::string& maMon,
                              int chiTieu,
                              dsa::ClassStatus status = dsa::ClassStatus::OPEN) {
        dsa::LopHocPhan lop;
        lop.maLop = maLop;
        lop.maMon = maMon;
        lop.tinChi = 3;
        lop.siSo = 0;
        lop.chiTieu = chiTieu;
        lop.trangThai = status;
        return sys.courseStore().insertClass(lop);
    }
};

std::vector<std::string> waitlistMssvs(const dsa::LopHocPhan* lop) {
    std::vector<std::string> out;
    if (lop == nullptr || lop->waitlist == nullptr) {
        return out;
    }
    for (const auto& node : lop->waitlist->getWaitingStudents()) {
        out.push_back(node.mssv);
    }
    return out;
}

void testCloseClassRules() {
    TestEnv env;
    env.bindHooks();
    env.addStudent("SV0");
    env.addStudent("SV1");
    env.addStudent("SV2");
    env.addStudent("SV3");
    dsa::LopHocPhan* lop = env.addClass("IT001.L1", "IT001", 1);

    assert(!env.sys.closeClass("").ok);
    assert(env.sys.closeClass("MISSING").code == "CLASS_NOT_FOUND");

    assert(env.sys.registerCourse("SV0", "IT001.L1").ok);
    assert(env.sys.joinWaitlist("SV1", "IT001.L1", "t1").ok);
    assert(env.sys.joinWaitlist("SV2", "IT001.L1", "t2").ok);
    assert(env.overload.getMostOverloaded() == "IT001.L1");

    env.resetCounters();
    const auto closeRes = env.sys.closeClass("IT001.L1");
    assert(closeRes.ok);
    assert(lop->trangThai == dsa::ClassStatus::CLOSED);
    assert(env.overload.getMostOverloaded().empty());
    assert(env.overloadRemoveCalls["IT001.L1"] == 1);
    assert(env.availabilityCalls["IT001.L1"] == 1);

    // Giu nguyen hang cho FIFO theo quy tac CLOSED
    assert(lop->waitlistSize == 2);
    assert((waitlistMssvs(lop) == std::vector<std::string>{"SV1", "SV2"}));

    // Dong lai -> ALREADY_CLOSED; chan vao cho, rut thu cong va xet don
    assert(env.sys.closeClass("IT001.L1").code == "ALREADY_CLOSED");
    assert(env.sys.joinWaitlist("SV3", "IT001.L1", "t3").code == "CLASS_CLOSED");
    assert(env.sys.leaveWaitlist("SV1", "IT001.L1").code == "CLASS_CLOSED_NO_MANUAL_LEAVE");
    assert(env.sys.promoteWaitlistForClass("IT001.L1") == 0);
}

void testIncreaseCapacityOpenAndClosed() {
    TestEnv env;
    env.bindHooks();
    env.addStudent("SV0");
    env.addStudent("SV_SKIP");
    env.addStudent("SV2");
    env.addStudent("SV3");
    env.addStudent("SV4");

    dsa::LopHocPhan* noWl = env.addClass("IT002.L1", "IT002", 2);
    assert(env.sys.increaseCapacity("", 5).code == "INVALID_ARGUMENT");
    assert(env.sys.increaseCapacity("IT002.L1", 0).code == "INVALID_CAPACITY");
    assert(env.sys.increaseCapacity("IT002.L1", 2).code == "INVALID_CAPACITY");
    assert(env.sys.increaseCapacity("MISSING", 5).code == "CLASS_NOT_FOUND");

    // Lop OPEN khong co waitlist: van goi notifyAvailability dung 1 lan (can ban sua Buoc 1)
    env.resetCounters();
    assert(env.sys.increaseCapacity("IT002.L1", 4).ok);
    assert(noWl->chiTieu == 4);
    assert(env.availabilityCalls["IT002.L1"] == 1);

    // Lop OPEN co waitlist: SV_SKIP het du dieu kien luc xet don
    dsa::LopHocPhan* lop = env.addClass("IT001.L1", "IT001", 1);
    assert(env.sys.registerCourse("SV0", "IT001.L1").ok);
    assert(env.sys.joinWaitlist("SV_SKIP", "IT001.L1", "t1").ok);
    assert(env.sys.joinWaitlist("SV2", "IT001.L1", "t2").ok);
    assert(env.sys.joinWaitlist("SV3", "IT001.L1", "t3").ok);
    assert(env.sys.joinWaitlist("SV4", "IT001.L1", "t4").ok);
    env.blockedPairs.insert("SV_SKIP|IT001.L1");

    env.resetCounters();
    assert(env.sys.increaseCapacity("IT001.L1", 3).ok);
    assert(lop->chiTieu == 3 && lop->siSo == 3);
    assert((lop->enrolledStudents == std::vector<std::string>{"SV0", "SV2", "SV3"}));
    assert(env.students["SV_SKIP"].lopDangCho.empty());
    assert((waitlistMssvs(lop) == std::vector<std::string>{"SV4"}));
    assert(lop->waitlistSize == 1);
    // Kiem tra khong goi lap sync/notify (yeu cau bien hadWaitlist o Buoc 1)
    assert(env.overloadUpdateCalls["IT001.L1"] == 1);
    assert(env.availabilityCalls["IT001.L1"] == 1);

    // Tang tiep: don SV4, het cho -> go khoi MC2b
    env.resetCounters();
    assert(env.sys.increaseCapacity("IT001.L1", 5).ok);
    assert(lop->siSo == 4 && lop->waitlistSize == 0);
    assert(env.overload.getMostOverloaded().empty());
    assert(env.overloadRemoveCalls["IT001.L1"] == 1);

    // Lop CLOSED: tang chi tieu khong xet don va khong dua lai vao Heap
    dsa::LopHocPhan* closedLop = env.addClass("IT003.L1", "IT003", 1);
    assert(env.sys.registerCourse("SV0", "IT003.L1").ok);
    assert(env.sys.joinWaitlist("SV2", "IT003.L1", "t1").ok);
    assert(env.sys.closeClass("IT003.L1").ok);

    env.resetCounters();
    assert(env.sys.increaseCapacity("IT003.L1", 3).ok);
    assert(closedLop->chiTieu == 3 && closedLop->siSo == 1);
    assert(closedLop->waitlistSize == 1);
    assert(env.overloadUpdateCalls["IT003.L1"] == 0);
    assert(env.overload.getMostOverloaded().empty());
}

void testConfirmAlternativeAndClosedCascade() {
    TestEnv env;
    env.bindHooks();
    env.addStudent("SV_FULL");
    env.addStudent("SV_FULL2");
    env.addStudent("SV_OTHER");
    env.addStudent("SV01");
    env.addStudent("SV02");
    env.addStudent("SV03");

    dsa::LopHocPhan* openWait = env.addClass("IT001.L1", "IT001", 1);
    dsa::LopHocPhan* closedWait = env.addClass("IT001.L_CLOSED", "IT001", 1);
    dsa::LopHocPhan* altOpen = env.addClass("IT001.L2", "IT001", 2);
    env.addClass("IT001.L_FULL", "IT001", 1);
    env.addClass("IT001.L_CLOSED_TGT", "IT001", 2, dsa::ClassStatus::CLOSED);
    env.addClass("IT002.L1", "IT002", 2);

    assert(env.sys.registerCourse("SV_FULL", "IT001.L1").ok);
    assert(env.sys.registerCourse("SV_FULL2", "IT001.L_CLOSED").ok);
    assert(env.sys.registerCourse("SV_OTHER", "IT001.L_FULL").ok);

    assert(env.sys.joinWaitlist("SV01", "IT001.L_CLOSED", "t1").ok);
    assert(env.sys.joinWaitlist("SV02", "IT001.L_CLOSED", "t2").ok);
    assert(env.sys.joinWaitlist("SV03", "IT001.L_CLOSED", "t3").ok);
    assert(env.sys.closeClass("IT001.L_CLOSED").ok);

    // SV02 dong thoi cho ca IT001.L1 (OPEN) va IT001.L_CLOSED (CLOSED)
    assert(env.sys.joinWaitlist("SV02", "IT001.L1", "t4").ok);

    // Cac ca tu choi
    assert(env.sys.confirmAlternativeRegistration("", "IT001.L2").code == "INVALID_ARGUMENT");
    assert(env.sys.confirmAlternativeRegistration("SV02", "").code == "INVALID_ARGUMENT");
    assert(env.sys.confirmAlternativeRegistration("NO_SV", "IT001.L2").code == "STUDENT_NOT_FOUND");
    assert(env.sys.confirmAlternativeRegistration("SV02", "MISSING").code == "CLASS_NOT_FOUND");
    assert(env.sys.confirmAlternativeRegistration("SV02", "IT001.L_CLOSED_TGT").code == "CLASS_CLOSED");
    assert(env.sys.confirmAlternativeRegistration("SV02", "IT001.L_FULL").code == "CLASS_FULL");
    assert(env.sys.confirmAlternativeRegistration("SV02", "IT002.L1").code == "INVALID_ALTERNATIVE");
    assert(env.sys.confirmAlternativeRegistration("SV02", "IT001.L1").code == "CLASS_FULL");

    env.blockedPairs.insert("SV02|IT001.L2");
    assert(env.sys.confirmAlternativeRegistration("SV02", "IT001.L2").code == "MOCK_INELIGIBLE");
    env.blockedPairs.erase("SV02|IT001.L2");

    // Ca hop le: goi qua registerCourse -> xoa day chuyen OPEN + CLOSED, giu thu tu FIFO
    env.resetCounters();
    const auto res = env.sys.confirmAlternativeRegistration("SV02", "IT001.L2");
    assert(res.ok);
    assert(altOpen->siSo == 1);
    assert((altOpen->enrolledStudents == std::vector<std::string>{"SV02"}));
    assert(env.students["SV02"].tongTinChi == 3);
    assert(env.students["SV02"].lopDangCho.empty());
    assert(std::find(env.students["SV02"].lopChinhThuc.begin(),
                     env.students["SV02"].lopChinhThuc.end(),
                     "IT001.L2") != env.students["SV02"].lopChinhThuc.end());

    assert(openWait->waitlistSize == 0);
    assert(env.overload.getMostOverloaded().empty());

    assert(closedWait->waitlistSize == 2);
    assert((waitlistMssvs(closedWait) == std::vector<std::string>{"SV01", "SV03"}));
    assert(env.overloadUpdateCalls["IT001.L_CLOSED"] == 0);
    assert(env.availabilityCalls["IT001.L2"] >= 1);

    // Ghi chu: sau khi xem getter trong OperationLog.h, co the assert them
    // trang thai "FAIL" / "OK" va log CASCADE_REMOVE_WAITLIST cho IT001.L_CLOSED.
}

}  // namespace

int main() {
    testCloseClassRules();
    testIncreaseCapacityOpenAndClosed();
    testConfirmAlternativeAndClosedCascade();
    std::cout << "[PASS] test_capacity_management\n";
    return 0;
}