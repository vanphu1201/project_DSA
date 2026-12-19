#include "core/coordinator/RegistrationSystem.h"
#include "core/models/Types.h"
#include "core/modules/CourseGroupIndex.h"
#include "core/modules/CourseRangeIndex.h"
#include "core/modules/EligibilityChecker.h"
#include "core/modules/EquivalenceManager.h"
#include "core/modules/ScheduleBitmask.h"
#include "core/repositories/CourseStore.h"
#include "core/repositories/CurriculumStore.h"
#include "core/repositories/StudentStore.h"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

namespace {

dsa::LopHocPhan makeSampleClass(const std::string& maLop,
                                const std::string& maMon,
                                int tinChi,
                                int chiTieu,
                                const std::vector<dsa::KhungGioHoc>& lichHoc,
                                dsa::ClassStatus status = dsa::ClassStatus::OPEN) {
    dsa::LopHocPhan lop;
    lop.maLop = maLop;
    lop.maMon = maMon;
    lop.tenMon = "Mon " + maMon;
    lop.giangVien = "GV Test";
    lop.maKhoa = "CNTT";
    lop.tinChi = tinChi;
    lop.siSo = 0;
    lop.chiTieu = chiTieu;
    lop.lichHoc = lichHoc;
    lop.trangThai = status;
    return lop;
}

void testScheduleBitmask() {
    dsa::ScheduleBitmask bitmask;
    dsa::HoSoSinhVien sv;
    sv.mssv = "23520001";

    // Lịch rỗng hợp lệ, không trùng
    assert(dsa::ScheduleBitmask::isValidSchedule({}));
    assert(!bitmask.hasConflict(sv, {}));
    assert(bitmask.addSchedule(sv, {}));
    assert(bitmask.removeSchedule(sv, {}));

    // Tiết biên 1 và 16, ngày biên 2 (Thứ 2) và 8 (Chủ nhật)
    const std::vector<dsa::KhungGioHoc> boundarySlots = {
        {2, 1, 1},
        {8, 16, 16},
    };
    assert(dsa::ScheduleBitmask::isValidSchedule(boundarySlots));
    assert(!bitmask.hasConflict(sv, boundarySlots));
    assert(bitmask.addSchedule(sv, boundarySlots));
    assert(sv.tkb[0] == 0x0001U);
    assert(sv.tkb[6] == 0x8000U);

    // 2 khung giờ sát nhau cùng ngày (1-3 vs 4-6): không trùng
    assert(bitmask.removeSchedule(sv, {{2, 1, 1}}));
    assert(sv.tkb[0] == 0U);
    assert(bitmask.addSchedule(sv, {{2, 1, 3}}));
    assert(!bitmask.hasConflict(sv, {{2, 4, 6}}));
    assert(bitmask.addSchedule(sv, {{2, 4, 6}}));

    // Chạm đúng 1 tiết biên (3 vs 3-5): báo trùng
    assert(bitmask.hasConflict(sv, {{2, 3, 5}}));
    assert(!bitmask.addSchedule(sv, {{2, 3, 5}}));

    // Tự trùng nội bộ trong cùng 1 lớp
    const std::vector<dsa::KhungGioHoc> selfOverlap = {
        {4, 1, 4},
        {4, 4, 6},
    };
    assert(!dsa::ScheduleBitmask::isValidSchedule(selfOverlap));
    assert(bitmask.hasConflict(sv, selfOverlap));
    assert(!bitmask.addSchedule(sv, selfOverlap));

    // Tính nguyên tử của addSchedule: buổi 1 rảnh (Thứ 3), buổi 2 trùng (Thứ 2) -> không bật sót bit
    const std::vector<dsa::KhungGioHoc> partialConflict = {
        {3, 1, 3},
        {2, 2, 3},
    };
    assert(!bitmask.addSchedule(sv, partialConflict));
    assert(sv.tkb[1] == 0U);

    // Dữ liệu sai miền ngày/tiết
    assert(!dsa::ScheduleBitmask::isValidSchedule({{1, 1, 2}}));
    assert(!dsa::ScheduleBitmask::isValidSchedule({{9, 1, 2}}));
    assert(!dsa::ScheduleBitmask::isValidSchedule({{2, 0, 2}}));
    assert(!dsa::ScheduleBitmask::isValidSchedule({{2, 1, 17}}));
    assert(!dsa::ScheduleBitmask::isValidSchedule({{2, 5, 3}}));
    assert(!bitmask.addSchedule(sv, {{9, 1, 2}}));
    assert(!bitmask.removeSchedule(sv, {{2, 0, 1}}));

    // removeSchedule chỉ gỡ đúng bit đã chọn, không ảnh hưởng bit khác
    assert(bitmask.removeSchedule(sv, {{2, 1, 3}}));
    assert(!bitmask.hasConflict(sv, {{2, 1, 3}}));
    assert(bitmask.hasConflict(sv, {{2, 4, 6}}));
    assert(sv.tkb[6] == 0x8000U);

    std::cout << "[PASS] testScheduleBitmask\n";
}

void testCourseRangeIndex() {
    dsa::CourseRangeIndex rangeIndex;

    dsa::LopHocPhan c1 = makeSampleClass(" it001.o11 ", " it001 ", 4, 40, {{2, 1, 3}});
    dsa::LopHocPhan c2 = makeSampleClass("IT001.O12", "IT001", 4, 40, {{3, 1, 3}});
    dsa::LopHocPhan c3 = makeSampleClass("IT003.O11", "IT003", 4, 40, {{4, 1, 3}});
    dsa::LopHocPhan c4 = makeSampleClass("SE101.O11", "SE101", 3, 40, {{5, 1, 3}},
                                         dsa::ClassStatus::CLOSED);
    dsa::LopHocPhan badEmpty = makeSampleClass("   ", "IT001", 4, 40, {{2, 1, 3}});

    // Từ chối nullptr, mã rỗng/khoảng trắng, và chèn trùng (sau chuẩn hóa)
    assert(!rangeIndex.insert(nullptr));
    assert(!rangeIndex.insert(&badEmpty));
    assert(rangeIndex.insert(&c1));
    assert(!rangeIndex.insert(&c1));

    dsa::LopHocPhan dupC1 = makeSampleClass("IT001.O11", "IT001", 4, 40, {{2, 1, 3}});
    assert(!rangeIndex.insert(&dupC1));

    assert(rangeIndex.insert(&c2));
    assert(rangeIndex.insert(&c3));
    assert(rangeIndex.insert(&c4));
    assert(rangeIndex.size() == 4);

    // Cận rỗng hoặc startCode > endCode -> trả rỗng
    assert(rangeIndex.rangeQuery("", "SE101").empty());
    assert(rangeIndex.rangeQuery("IT001", "   ").empty());
    assert(rangeIndex.rangeQuery("SE101", "IT001").empty());

    // startCode == endCode (có khoảng trắng/chữ thường) -> lấy đủ mọi lớp của IT001
    const auto exact = rangeIndex.rangeQuery(" it001 ", "IT001");
    assert(exact.size() == 2);
    assert(exact[0] == &c1 && exact[1] == &c2);

    // Đoạn đóng [IT001, SE101]: không bỏ sót cận trên SE101 và gồm cả lớp CLOSED
    const auto fullRange = rangeIndex.rangeQuery("it001", " se101 ");
    assert(fullRange.size() == 4);
    assert(fullRange[0] == &c1);
    assert(fullRange[1] == &c2);
    assert(fullRange[2] == &c3);
    assert(fullRange[3] == &c4);

    // remove theo chuẩn hóa + không delete đối tượng gốc
    assert(rangeIndex.remove(" it001 ", " it001.o11 "));
    assert(!rangeIndex.remove("IT001", "IT001.O11"));
    assert(rangeIndex.size() == 3);
    assert(c1.maMon == " it001 ");

    const auto afterRemove = rangeIndex.rangeQuery("IT001", "IT001");
    assert(afterRemove.size() == 1 && afterRemove[0] == &c2);

    std::cout << "[PASS] testCourseRangeIndex\n";
}

void testStoresAndGroupIndex() {
    // 1. StudentStore: upsert giữ ổn định địa chỉ con trỏ HoSoSinhVien*
    dsa::StudentStore studentStore;
    dsa::HoSoSinhVien invalidSv;
    assert(!studentStore.upsertStudent(invalidSv));

    dsa::HoSoSinhVien sv;
    sv.mssv = "23520001";
    sv.hoTen = "Nguyen Van A";
    sv.maNganh = "CNTT";
    sv.tongTinChi = 8;
    assert(studentStore.upsertStudent(sv));

    dsa::HoSoSinhVien* ptr1 = studentStore.findStudent("23520001");
    assert(ptr1 != nullptr && ptr1->hoTen == "Nguyen Van A");

    sv.hoTen = "Nguyen Van A Updated";
    sv.tongTinChi = 12;
    assert(studentStore.upsertStudent(sv));

    dsa::HoSoSinhVien* ptr2 = studentStore.findStudent("23520001");
    assert(ptr2 == ptr1);
    assert(ptr2->hoTen == "Nguyen Van A Updated" && ptr2->tongTinChi == 12);
    assert(studentStore.size() == 1);
    assert(studentStore.removeStudent("23520001"));
    assert(!studentStore.removeStudent("23520001"));
    assert(studentStore.empty());

    // 2. CurriculumStore: chuẩn hóa và loại trùng môn trong ngành
    dsa::CurriculumStore curriculumStore;
    assert(!curriculumStore.setCurriculum("   ", {"IT001"}));
    assert(curriculumStore.setCurriculum(" cntt ", {" it001 ", "IT001", "ma001", "   ", "IT003"}));

    const auto* list = curriculumStore.getCurriculum("CNTT");
    assert(list != nullptr && list->size() == 3);
    assert(curriculumStore.isCourseInCurriculum("cntt", " it001 "));
    assert(curriculumStore.isCourseInCurriculum("CNTT", "MA001"));
    assert(!curriculumStore.isCourseInCurriculum("CNTT", "SE101"));

    // 3. CourseGroupIndex: chặn trùng maLop, giữ cả OPEN/CLOSED, xóa key rỗng khi gỡ lớp cuối
    dsa::CourseGroupIndex groupIndex;
    dsa::LopHocPhan g1 = makeSampleClass(" it001.o11 ", " it001 ", 4, 40, {{2, 1, 3}});
    dsa::LopHocPhan g2 = makeSampleClass("IT001.O12", "IT001", 4, 40, {{3, 1, 3}},
                                         dsa::ClassStatus::CLOSED);
    dsa::LopHocPhan g1Dup = makeSampleClass("IT001.O11", "IT001", 4, 40, {{2, 1, 3}});

    assert(!groupIndex.addClass(nullptr));
    assert(groupIndex.addClass(&g1));
    assert(!groupIndex.addClass(&g1Dup));
    assert(groupIndex.addClass(&g2));
    assert(groupIndex.size() == 1);

    const auto classes = groupIndex.getClassesByCourse(" it001 ");
    assert(classes.size() == 2);
    assert(classes[0] == &g1 && classes[1] == &g2);
    assert(groupIndex.getClassesByCourse("MISSING").empty());

    assert(groupIndex.removeClass("it001", "it001.o11"));
    assert(groupIndex.size() == 1);
    assert(groupIndex.removeClass("IT001", "IT001.O12"));
    assert(groupIndex.size() == 0 && groupIndex.empty());
    assert(groupIndex.getClassesByCourse("IT001").empty());

    // Đảm bảo không delete đối tượng LopHocPhan* gốc
    assert(g1.tinChi == 4 && g2.trangThai == dsa::ClassStatus::CLOSED);

    std::cout << "[PASS] testStoresAndGroupIndex\n";
}

void testEligibilityChecker() {
    dsa::CurriculumStore curriculumStore;
    dsa::CourseStore courseStore;
    dsa::EquivalenceManager eqManager;
    dsa::ScheduleBitmask bitmask;
    dsa::CourseGroupIndex groupIndex;
    dsa::EligibilityChecker checker;

    curriculumStore.setCurriculum("CNTT", {"IT001", "IT002", "IT003", "IT004", "MA001"});

    dsa::LopHocPhan* enrolledCls = courseStore.insertClass(
        makeSampleClass("IT001.O11", "IT001", 4, 30, {{2, 1, 3}}));
    dsa::LopHocPhan* sameMonActive = courseStore.insertClass(
        makeSampleClass("IT001.O12", "IT001", 4, 30, {{4, 1, 3}}));
    dsa::LopHocPhan* waitlistedCls = courseStore.insertClass(
        makeSampleClass("IT002.O11", "IT002", 4, 1, {{5, 1, 3}}));
    waitlistedCls->siSo = 1;  // lớp đầy để sinh viên đang xếp chờ
    dsa::LopHocPhan* parallelCandidate = courseStore.insertClass(
        makeSampleClass("IT002.O12", "IT002", 4, 30, {{5, 4, 6}}));
    dsa::LopHocPhan* passedCls = courseStore.insertClass(
        makeSampleClass("IT003.O11", "IT003", 4, 30, {{6, 1, 3}}));
    dsa::LopHocPhan* conflictCls = courseStore.insertClass(
        makeSampleClass("IT004.O11", "IT004", 3, 30, {{2, 2, 4}}));
    dsa::LopHocPhan* closedCls = courseStore.insertClass(
        makeSampleClass("MA001.O11", "MA001", 3, 30, {{6, 4, 6}}, dsa::ClassStatus::CLOSED));
    dsa::LopHocPhan* outsideCurriculum = courseStore.insertClass(
        makeSampleClass("SE101.O11", "SE101", 3, 30, {{7, 1, 3}}));

    groupIndex.addClass(enrolledCls);
    groupIndex.addClass(sameMonActive);
    groupIndex.addClass(waitlistedCls);
    groupIndex.addClass(parallelCandidate);
    groupIndex.addClass(passedCls);
    groupIndex.addClass(conflictCls);
    groupIndex.addClass(closedCls);
    groupIndex.addClass(outsideCurriculum);

    checker.setContext(&curriculumStore, &courseStore, &eqManager, &bitmask, &groupIndex);

    dsa::HoSoSinhVien sv;
    sv.mssv = "23520001";
    sv.maNganh = "CNTT";
    sv.monDaDat = {"IT003"};
    sv.lopChinhThuc = {"IT001.O11"};
    sv.lopDangCho = {{"IT002.O11", "2026-12-19T08:00:00"}};  // đang chờ lớp khác cùng môn IT002
    sv.tongTinChi = 24;
    sv.gioiHanTinChi = 0;  // dùng hạn mức mặc định 28
    assert(bitmask.addSchedule(sv, enrolledCls->lichHoc));

    // Đủ điều kiện + quy tắc xếp chờ song song (đang chờ IT002.O11 vẫn qua lọc cho IT002.O12)
    assert(checker.checkEligibility(sv, *parallelCandidate, true).ok);

    // Ngoài CTĐT
    assert(checker.checkEligibility(sv, *outsideCurriculum, true).code == "NOT_IN_CURRICULUM");

    // Vượt 28 tín chỉ mặc định (24 + 4 = 28 -> OK; 25 + 4 = 29 -> chặn)
    sv.tongTinChi = 25;
    assert(checker.checkEligibility(sv, *parallelCandidate, true).code == "CREDIT_LIMIT_EXCEEDED");
    sv.tongTinChi = 24;

    // Đã thi đạt
    assert(checker.checkEligibility(sv, *passedCls, true).code == "COURSE_ALREADY_PASSED");

    // Trùng lớp chính thức (cùng mã lớp & khác mã lớp cùng mã môn)
    assert(checker.checkEligibility(sv, *enrolledCls, true).code == "ALREADY_ENROLLED");
    assert(checker.checkEligibility(sv, *sameMonActive, true).code == "DUPLICATE_ACTIVE_COURSE");

    // Trùng lịch
    assert(checker.checkEligibility(sv, *conflictCls, true).code == "SCHEDULE_CONFLICT");

    // Lớp CLOSED và lớp đầy
    assert(checker.checkEligibility(sv, *closedCls, true).code == "CLASS_CLOSED");
    assert(checker.checkEligibility(sv, *waitlistedCls, true).code == "CLASS_FULL");
    assert(checker.checkEligibility(sv, *waitlistedCls, false).ok);  // joinWaitlist bỏ check chỗ

    // Lọc hàng loạt trong phạm vi CTĐT -> chỉ còn IT002.O12 (xếp chờ song song vẫn qua)
    const auto filteredByList = checker.filterEligibleClasses(
        sv, {enrolledCls, sameMonActive, waitlistedCls, parallelCandidate,
             passedCls, conflictCls, closedCls, outsideCurriculum, nullptr});
    assert(filteredByList.size() == 1 && filteredByList[0] == parallelCandidate);

    const auto filteredForStudent = checker.filterEligibleClassesForStudent(sv);
    assert(filteredForStudent.size() == 1 && filteredForStudent[0] == parallelCandidate);

    std::cout << "[PASS] testEligibilityChecker\n";
}

void testCourseAdministration() {
    dsa::RegistrationSystem sys;

    // Mở lớp hợp lệ
    dsa::LopHocPhan validCls = makeSampleClass("IT001.O11", "IT001", 4, 30, {{2, 1, 3}});
    assert(sys.openClass(validCls).ok);
    assert(sys.courseStore().findClass("IT001.O11") != nullptr);

    // Mở lớp trùng mã
    assert(sys.openClass(validCls).code == "DUPLICATE_CLASS");

    // Mở lớp lịch lỗi
    dsa::LopHocPhan badSched = makeSampleClass("IT002.O11", "IT002", 4, 30, {{2, 5, 3}});
    assert(sys.openClass(badSched).code == "INVALID_SCHEDULE");

    // updateClass khi chưa có sinh viên: được đổi lịch, tín chỉ, giảng viên
    dsa::LopHocPhan editNoStudents = validCls;
    editNoStudents.lichHoc = {{4, 1, 3}};
    editNoStudents.tinChi = 3;
    editNoStudents.giangVien = "GV Moi";
    assert(sys.updateClass(editNoStudents).ok);
    assert(sys.courseStore().findClass("IT001.O11")->tinChi == 3);
    assert(sys.courseStore().findClass("IT001.O11")->lichHoc[0].thu == 4);

    // Giả lập đã có sinh viên đăng ký chính thức
    dsa::LopHocPhan* stored = sys.courseStore().findClass("IT001.O11");
    stored->siSo = 2;
    stored->enrolledStudents = {"SV1", "SV2"};

    // Giảm chỉ tiêu < sĩ số -> từ chối
    dsa::LopHocPhan lowerCap = *stored;
    lowerCap.chiTieu = 1;
    assert(sys.updateClass(lowerCap).code == "INVALID_CAPACITY");

    // Đổi mã môn -> từ chối
    dsa::LopHocPhan changeMon = *stored;
    changeMon.maMon = "IT999";
    assert(sys.updateClass(changeMon).code == "CANNOT_CHANGE_COURSE_CODE");

    // Đổi lịch khi đã có SV -> khóa
    dsa::LopHocPhan changeSched = *stored;
    changeSched.lichHoc = {{5, 1, 3}};
    assert(sys.updateClass(changeSched).code == "SCHEDULE_LOCKED_HAS_STUDENTS");

    // Đổi tín chỉ khi đã có SV -> khóa
    dsa::LopHocPhan changeCredits = *stored;
    changeCredits.tinChi = 4;
    assert(sys.updateClass(changeCredits).code == "CREDITS_LOCKED_HAS_STUDENTS");

    // Giữ nguyên lịch & tín chỉ, tăng chỉ tiêu + đổi giảng viên -> cho phép
    dsa::LopHocPhan validEdit = *stored;
    validEdit.chiTieu = 45;
    validEdit.giangVien = "GV Cap Nhat";
    assert(sys.updateClass(validEdit).ok);
    assert(stored->chiTieu == 45 && stored->giangVien == "GV Cap Nhat");

    std::cout << "[PASS] testCourseAdministration\n";
}

}  // namespace

int main() {
    testScheduleBitmask();
    testCourseRangeIndex();
    testStoresAndGroupIndex();
    testEligibilityChecker();
    testCourseAdministration();
    std::cout << "[PASS] All 5 Tuong module unit tests passed\n";
    return 0;
}
