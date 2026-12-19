#include "core/coordinator/RegistrationSystem.h"

#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

dsa::LopHocPhan makeClass(const std::string& maLop,
                          const std::string& maMon,
                          int tinChi,
                          int chiTieu,
                          dsa::ClassStatus status = dsa::ClassStatus::OPEN) {
    dsa::LopHocPhan lop;
    lop.maLop = maLop;
    lop.maMon = maMon;
    lop.tinChi = tinChi;
    lop.chiTieu = chiTieu;
    lop.siSo = 0;
    lop.trangThai = status;
    lop.lichHoc.push_back(dsa::KhungGioHoc{2, 1, 3});
    return lop;
}

void attachBasicHooks(dsa::RegistrationSystem& sys,
                      std::map<std::string, dsa::HoSoSinhVien>& students) {
    dsa::CoreHooks hooks;
    hooks.findStudent = [&students](const std::string& mssv) -> dsa::HoSoSinhVien* {
        auto it = students.find(mssv);
        return it != students.end() ? &it->second : nullptr;
    };
    hooks.checkEligibility = [](const dsa::HoSoSinhVien& sv, const dsa::LopHocPhan&, bool)
        -> dsa::OperationResult {
        if (sv.tongTinChi >= 99) {
            return {false, "CREDIT_LIMIT", "Vuot gioi han tin chi"};
        }
        return {true, "OK", ""};
    };
    hooks.addSchedule = [](dsa::HoSoSinhVien&, const std::vector<dsa::KhungGioHoc>&) {
        return true;
    };
    hooks.removeSchedule = [](dsa::HoSoSinhVien&, const std::vector<dsa::KhungGioHoc>&) {
        return true;
    };
    hooks.isEquivalent = [](const std::string& a, const std::string& b) {
        return (a == "IT001" && b == "CSC101") || (a == "CSC101" && b == "IT001");
    };
    sys.setHooks(hooks);
}

void testRegisterAndWaitlistFlow() {
    dsa::RegistrationSystem sys;
    std::map<std::string, dsa::HoSoSinhVien> students;
    students["SV1"] = {"SV1", "An", "CNTT", {}, {}, {}, 0, 20, {}};
    students["SV2"] = {"SV2", "Binh", "CNTT", {}, {}, {}, 0, 20, {}};
    attachBasicHooks(sys, students);

    assert(sys.courseStore().insertClass(makeClass("IT001.O11", "IT001", 4, 1)) != nullptr);

    assert(sys.registerCourse("SV1", "IT001.O11").ok);
    assert(sys.registerCourse("SV1", "IT001.O11").code == "ALREADY_ENROLLED");
    assert(sys.registerCourse("SV2", "IT001.O11").code == "CLASS_FULL");
    assert(sys.joinWaitlist("SV2", "IT001.O11", "t1").ok);
    assert(sys.joinWaitlist("SV2", "IT001.O11", "t2").code == "ALREADY_IN_WAITLIST");
    assert(sys.courseStore().findClass("IT001.O11")->waitlistSize == 1);
    assert(students["SV2"].lopDangCho.size() == 1);

    assert(sys.leaveWaitlist("SV2", "IT001.O11").ok);
    assert(sys.courseStore().findClass("IT001.O11")->waitlistSize == 0);
    assert(students["SV2"].lopDangCho.empty());

    std::cout << "[PASS] testRegisterAndWaitlistFlow\n";
}

void testClosedClassRulesAndCascadeRemoval() {
    dsa::RegistrationSystem sys;
    std::map<std::string, dsa::HoSoSinhVien> students;
    students["SV1"] = {"SV1", "An", "CNTT", {}, {}, {}, 0, 20, {}};
    students["SV2"] = {"SV2", "Binh", "CNTT", {}, {}, {}, 0, 20, {}};
    students["SV3"] = {"SV3", "Cuc", "CNTT", {}, {}, {}, 0, 20, {}};

    int heapUpdatesForClosed = 0;
    dsa::CoreHooks hooks;
    hooks.findStudent = [&students](const std::string& mssv) -> dsa::HoSoSinhVien* {
        auto it = students.find(mssv);
        return it != students.end() ? &it->second : nullptr;
    };
    hooks.checkEligibility = [](const dsa::HoSoSinhVien&, const dsa::LopHocPhan&, bool)
        -> dsa::OperationResult { return {true, "OK", ""}; };
    hooks.isEquivalent = [](const std::string& a, const std::string& b) {
        return (a == "IT001" && b == "CSC101") || (a == "CSC101" && b == "IT001");
    };
    hooks.onOverloadUpdate = [&](const std::string& maLop, std::size_t) {
        if (maLop == "CSC101.CLOSED") {
            ++heapUpdatesForClosed;
        }
    };
    hooks.onOverloadRemove = [&](const std::string& maLop) {
        if (maLop == "CSC101.CLOSED") {
            ++heapUpdatesForClosed;
        }
        return true;
    };
    sys.setHooks(hooks);

    dsa::LopHocPhan closedClass = makeClass("CSC101.CLOSED", "CSC101", 4, 1);
    closedClass.siSo = 1;
    assert(sys.courseStore().insertClass(closedClass) != nullptr);
    assert(sys.courseStore().insertClass(makeClass("IT001.O12", "IT001", 4, 2)) != nullptr);

    assert(sys.joinWaitlist("SV2", "CSC101.CLOSED", "t1").ok);
    assert(sys.joinWaitlist("SV3", "CSC101.CLOSED", "t2").ok);

    sys.courseStore().findClass("CSC101.CLOSED")->trangThai = dsa::ClassStatus::CLOSED;
    heapUpdatesForClosed = 0;

    // Không vào chờ, không rút thủ công ở lớp CLOSED
    assert(sys.joinWaitlist("SV1", "CSC101.CLOSED", "t3").code == "CLASS_CLOSED");
    assert(sys.leaveWaitlist("SV2", "CSC101.CLOSED").code == "CLASS_CLOSED_NO_MANUAL_LEAVE");

    // Xóa dây chuyền tự động khi SV2 có suất chính thức ở môn tương đương IT001
    const std::size_t logStart = sys.operationLog().entries().size();
    assert(sys.registerCourse("SV2", "IT001.O12").ok);
    assert(sys.courseStore().findClass("CSC101.CLOSED")->waitlistSize == 1);
    assert(sys.courseStore().findClass("CSC101.CLOSED")->waitlist->front()->mssv == "SV3");
    assert(heapUpdatesForClosed == 0);

    bool foundClosedCascadeLog = false;
    const auto& logs = sys.operationLog().entries();
    for (std::size_t i = logStart; i < logs.size(); ++i) {
        if (logs[i].actionType == "CASCADE_REMOVE_WAITLIST" &&
            logs[i].relatedId == "CSC101.CLOSED") {
            foundClosedCascadeLog = true;
            break;
        }
    }
    assert(foundClosedCascadeLog);

    std::cout << "[PASS] testClosedClassRulesAndCascadeRemoval\n";
}

void testCancelRegistrationAndFifoPromotionSkip() {
    dsa::RegistrationSystem sys;
    std::map<std::string, dsa::HoSoSinhVien> students;
    students["SV1"] = {"SV1", "An", "CNTT", {}, {}, {}, 0, 20, {}};
    students["SV2"] = {"SV2", "Binh", "CNTT", {}, {}, {}, 0, 20, {}};
    students["SV3"] = {"SV3", "Cuc", "CNTT", {}, {}, {}, 0, 20, {}};
    attachBasicHooks(sys, students);

    assert(sys.courseStore().insertClass(makeClass("IT001.O11", "IT001", 4, 1)) != nullptr);
    assert(sys.registerCourse("SV1", "IT001.O11").ok);
    assert(sys.joinWaitlist("SV2", "IT001.O11", "t1").ok);
    assert(sys.joinWaitlist("SV3", "IT001.O11", "t2").ok);

    // Giả lập SV2 mất điều kiện sau khi đã vào chờ -> bị bỏ qua, SV3 được đôn
    students["SV2"].tongTinChi = 99;
    assert(sys.cancelRegistration("SV1", "IT001.O11").ok);

    const dsa::LopHocPhan* cls = sys.courseStore().findClass("IT001.O11");
    assert(cls->siSo == 1);
    assert(cls->enrolledStudents.size() == 1 && cls->enrolledStudents[0] == "SV3");
    assert(cls->waitlistSize == 0);
    assert(students["SV1"].lopChinhThuc.empty() && students["SV1"].tongTinChi == 0);
    assert(students["SV2"].lopDangCho.empty());
    assert(students["SV3"].lopChinhThuc.size() == 1 && students["SV3"].tongTinChi == 4);

    std::cout << "[PASS] testCancelRegistrationAndFifoPromotionSkip\n";
}

void testCancelClassCleansAllIndicesAndProfilesBeforeFree() {
    dsa::RegistrationSystem sys;
    std::map<std::string, dsa::HoSoSinhVien> students;
    students["SV1"] = {"SV1", "An", "CNTT", {}, {}, {}, 0, 20, {}};
    students["SV2"] = {"SV2", "Binh", "CNTT", {}, {}, {}, 0, 20, {}};

    int rangeRemoved = 0;
    int overloadRemoved = 0;
    int prefixRemoved = 0;
    int groupRemoved = 0;
    int scheduleRemoved = 0;

    dsa::CoreHooks hooks;
    hooks.findStudent = [&students](const std::string& mssv) -> dsa::HoSoSinhVien* {
        auto it = students.find(mssv);
        return it != students.end() ? &it->second : nullptr;
    };
    hooks.checkEligibility = [](const dsa::HoSoSinhVien&, const dsa::LopHocPhan&, bool)
        -> dsa::OperationResult { return {true, "OK", ""}; };
    hooks.removeSchedule = [&](dsa::HoSoSinhVien&, const std::vector<dsa::KhungGioHoc>&) {
        ++scheduleRemoved;
        return true;
    };
    // Đảm bảo cả 4 chỉ mục phụ đều được gỡ KHI bản ghi gốc vẫn còn trong CourseStore!
    hooks.onRangeRemove = [&](const std::string&, const std::string& maLop) {
        assert(sys.courseStore().findClass(maLop) != nullptr);
        ++rangeRemoved;
        return true;
    };
    hooks.onOverloadRemove = [&](const std::string& maLop) {
        assert(sys.courseStore().findClass(maLop) != nullptr);
        ++overloadRemoved;
        return true;
    };
    hooks.onPrefixRemove = [&](const std::string& maLop) {
        assert(sys.courseStore().findClass(maLop) != nullptr);
        ++prefixRemoved;
        return true;
    };
    hooks.onGroupRemove = [&](const std::string&, const std::string& maLop) {
        assert(sys.courseStore().findClass(maLop) != nullptr);
        ++groupRemoved;
        return true;
    };
    sys.setHooks(hooks);

    assert(!sys.cancelClass("MISSING").ok);

    assert(sys.courseStore().insertClass(makeClass("IT001.O11", "IT001", 4, 1)) != nullptr);
    assert(sys.registerCourse("SV1", "IT001.O11").ok);
    assert(sys.joinWaitlist("SV2", "IT001.O11", "t1").ok);

    assert(sys.cancelClass("IT001.O11").ok);
    assert(sys.courseStore().findClass("IT001.O11") == nullptr);
    assert(rangeRemoved == 1);
    assert(overloadRemoved == 1);
    assert(prefixRemoved == 1);
    assert(groupRemoved == 1);
    assert(scheduleRemoved == 1);
    assert(students["SV1"].lopChinhThuc.empty() && students["SV1"].tongTinChi == 0);
    assert(students["SV2"].lopDangCho.empty());
    assert(!sys.cancelClass("IT001.O11").ok);

    std::cout << "[PASS] testCancelClassCleansAllIndicesAndProfilesBeforeFree\n";
}

}  // namespace

int main() {
    testRegisterAndWaitlistFlow();
    testClosedClassRulesAndCascadeRemoval();
    testCancelRegistrationAndFifoPromotionSkip();
    testCancelClassCleansAllIndicesAndProfilesBeforeFree();
    std::cout << "[PASS] All 4 Core Registration integration tests passed\n";
    return 0;
}
