#include "core/coordinator/BulkLoader.h"
#include "core/modules/CourseGroupIndex.h"
#include "core/modules/CourseRangeIndex.h"
#include "core/modules/EquivalenceManager.h"
#include "core/modules/OperationLog.h"
#include "core/modules/OverloadManager.h"
#include "core/modules/PrefixSearch.h"
#include "core/modules/Waitlist.h"
#include "core/repositories/CourseStore.h"
#include "core/repositories/CurriculumStore.h"
#include "core/repositories/StudentStore.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {

    namespace fs = std::filesystem;

    int gFailures = 0;

    void expectTrue(bool cond, const char* expr, int line) {
        if (!cond) {
            std::cerr << "[FAIL] line " << line << ": " << expr << '\n';
            ++gFailures;
        }
    }

#define EXPECT_TRUE(expr) expectTrue((expr), #expr, __LINE__)

    void writeRawFile(const fs::path& path, const std::string& content) {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << content;
    }

    bool hasWarningContaining(const dsa::BulkLoadReport& report, const std::string& needle) {
        for (const std::string& w : report.warnings) {
            if (w.find(needle) != std::string::npos) {
                return true;
            }
        }
        return false;
    }

    void seedFixture(const fs::path& dir) {
        fs::create_directories(dir);
        writeRawFile(dir / "ctdt.json", R"({
  "curricula": [
    { "maNganh": "CNTT", "maMonList": ["IT001", "IT002", "IT003", "MA001"] },
    { "maNganh": "KTPM", "maMonList": ["IT001", "SE101", "MA001"] }
  ]
})");
        writeRawFile(dir / "lop_hoc_phan.json", R"({
  "classes": [
    {
      "maLop": "IT001.O11", "maMon": "IT001", "tenMon": "Nhap mon lap trinh",
      "giangVien": "A", "maKhoa": "CNTT", "tinChi": 4, "siSo": 2, "chiTieu": 1,
      "trangThai": "OPEN",
      "lichHoc": [{ "thu": 2, "tietBatDau": 1, "tietKetThuc": 3 }]
    },
    {
      "maLop": "IT001.O12", "maMon": "IT001", "tenMon": "Nhap mon lap trinh",
      "giangVien": "B", "maKhoa": "CNTT", "tinChi": 4, "siSo": 0, "chiTieu": 2,
      "trangThai": "OPEN",
      "lichHoc": [{ "thu": 4, "tietBatDau": 1, "tietKetThuc": 3 }]
    },
    {
      "maLop": "SE101.O11", "maMon": "SE101", "tenMon": "Cong nghe phan mem",
      "giangVien": "C", "maKhoa": "KTPM", "tinChi": 3, "siSo": 5, "chiTieu": 2,
      "trangThai": "CLOSED",
      "lichHoc": [{ "thu": 5, "tietBatDau": 7, "tietKetThuc": 9 }]
    }
  ]
})");
        writeRawFile(dir / "ho_so_sv.json", R"({
  "students": [
    {
      "mssv": "23520001", "hoTen": "An", "maNganh": "CNTT",
      "monDaDat": ["MA001"],
      "lopChinhThuc": ["IT001.O11"],
      "lopDangCho": [],
      "gioiHanTinChi": 20
    },
    {
      "mssv": "23520005", "hoTen": "Dung", "maNganh": "CNTT",
      "monDaDat": [],
      "lopChinhThuc": [],
      "lopDangCho": [
        { "maLop": "IT001.O11", "thoiDiemGhiDanh": "2026-12-18T08:00:00" }
      ],
      "gioiHanTinChi": 20
    },
    {
      "mssv": "23520002", "hoTen": "Binh", "maNganh": "CNTT",
      "monDaDat": [],
      "lopChinhThuc": [],
      "lopDangCho": [
        { "maLop": "IT001.O11", "thoiDiemGhiDanh": "2026-12-18T08:00:00" },
        { "maLop": "SE101.O11", "thoiDiemGhiDanh": "2026-12-18T07:00:00" }
      ],
      "gioiHanTinChi": 20
    },
    {
      "mssv": "23520003", "hoTen": "Cuc", "maNganh": "KTPM",
      "monDaDat": [],
      "lopChinhThuc": ["IT001.O12", "SE101.O11"],
      "lopDangCho": [
        { "maLop": "IT001.O11", "thoiDiemGhiDanh": "2026-12-18T07:55:00" }
      ],
      "gioiHanTinChi": 20
    }
  ]
})");
        writeRawFile(dir / "quy_dinh_tuong_duong.json", R"({
  "equivalences": [
    { "maMonA": "IT001", "maMonB": "IT002" },
    { "maMonA": "MA001", "maMonB": "CSC999" }
  ]
})");
    }

    void detachWaitlists(dsa::CourseStore& store) {
        store.forEach([](const std::string&, dsa::LopHocPhan* lop) {
            if (lop != nullptr) {
                lop->waitlist = nullptr;
            }
            });
    }

}  // namespace

int main() {
    const fs::path inDir = fs::temp_directory_path() / "dsa_bulk_loader_test";
    std::error_code ec;
    fs::remove_all(inDir, ec);
    seedFixture(inDir);

    dsa::BulkLoader loader;
    EXPECT_TRUE(loader.loadFromDirectory(inDir.string()).code == "NO_TARGETS");

    dsa::CourseStore courseStore;
    dsa::StudentStore studentStore;
    dsa::CurriculumStore curriculumStore;
    dsa::CourseRangeIndex rangeIndex;
    dsa::CourseGroupIndex groupIndex;
    dsa::PrefixSearch prefixSearch;
    dsa::OverloadManager overloadManager;
    dsa::EquivalenceManager eqManager;
    dsa::OperationLog opLog;

    std::vector<std::unique_ptr<dsa::Waitlist>> ownedWaitlists;

    dsa::BulkLoadTargets targets;
    targets.courseStore = &courseStore;
    targets.studentStore = &studentStore;
    targets.curriculumStore = &curriculumStore;
    targets.rangeIndex = &rangeIndex;
    targets.groupIndex = &groupIndex;
    targets.prefixSearch = &prefixSearch;
    targets.overloadManager = &overloadManager;
    targets.equivalenceManager = &eqManager;
    targets.operationLog = &opLog;
    targets.ensureWaitlist = [&](dsa::LopHocPhan&) -> dsa::Waitlist* {
        ownedWaitlists.push_back(std::make_unique<dsa::Waitlist>());
        return ownedWaitlists.back().get();
        };

    dsa::BulkLoadReport report;
    const dsa::OperationResult res = loader.loadFromDirectory(inDir.string(), targets, &report);
    EXPECT_TRUE(res.ok);
    EXPECT_TRUE(report.curriculumCount == 2);
    EXPECT_TRUE(report.classCount == 3);
    EXPECT_TRUE(report.studentCount == 4);
    EXPECT_TRUE(report.appliedEquivalenceRules == 1);
    EXPECT_TRUE(report.skippedInvalidEquivalenceRules == 1);
    EXPECT_TRUE(eqManager.isEquivalent("IT001", "IT002"));
    EXPECT_TRUE(!eqManager.isValidCourse("CSC999"));

    // Kiểm tra đồng bộ siSo / tongTinChi / tkb[7] và cảnh báo lệch siSo
    const dsa::LopHocPhan* it001O11 = courseStore.findClass("IT001.O11");
    const dsa::LopHocPhan* se101O11 = courseStore.findClass("SE101.O11");
    EXPECT_TRUE(it001O11 != nullptr && it001O11->siSo == 1 && it001O11->enrolledStudents.size() == 1);
    EXPECT_TRUE(se101O11 != nullptr && se101O11->siSo == 1);
    EXPECT_TRUE(hasWarningContaining(report, "SE101.O11"));
    EXPECT_TRUE(hasWarningContaining(report, "23520003"));

    const dsa::HoSoSinhVien* sv3 = studentStore.findStudent("23520003");
    EXPECT_TRUE(sv3 != nullptr && sv3->tongTinChi == 7);
    EXPECT_TRUE(sv3 != nullptr && sv3->tkb[2] == 0x0007u);  // Thứ 4, tiết 1..3
    EXPECT_TRUE(sv3 != nullptr && sv3->tkb[3] == 0x01C0u);  // Thứ 5, tiết 7..9

    // Kiểm tra RangeIndex, GroupIndex, PrefixSearch
    EXPECT_TRUE(rangeIndex.rangeQuery("IT001", "IT001").size() == 2);
    EXPECT_TRUE(groupIndex.getClassesByCourse("IT001").size() == 2);
    EXPECT_TRUE(!prefixSearch.searchPrefix("IT001", 5).empty());

    // Kiểm tra thứ tự FIFO + tie-break MSSV trên IT001.O11
    EXPECT_TRUE(it001O11 != nullptr && it001O11->waitlistSize == 3);
    EXPECT_TRUE(it001O11 != nullptr && it001O11->waitlist != nullptr);
    const std::vector<dsa::WaitlistNode> fifo = it001O11->waitlist->getWaitingStudents();
    EXPECT_TRUE(fifo.size() == 3);
    EXPECT_TRUE(fifo[0].mssv == "23520003");  // 07:55:00
    EXPECT_TRUE(fifo[1].mssv == "23520002");  // 08:00:00, MSSV nhỏ hơn
    EXPECT_TRUE(fifo[2].mssv == "23520005");  // 08:00:00, MSSV lớn hơn

    // Lớp CLOSED vẫn giữ Waitlist nhưng không vào OverloadManager Heap
    EXPECT_TRUE(se101O11 != nullptr && se101O11->waitlistSize == 1);
    EXPECT_TRUE(report.overloadedClassCount == 1);
    EXPECT_TRUE(overloadManager.getMostOverloaded() == "IT001.O11");
    EXPECT_TRUE(!opLog.entries().empty() && opLog.entries().back().actionType == "BULK_LOAD");

    // Kiểm tra nạp lại lần 2 ở chế độ dropConflictingWaitlist = true
    detachWaitlists(courseStore);
    ownedWaitlists.clear();
    dsa::BulkLoadOptions strictOpts;
    strictOpts.dropConflictingWaitlist = true;
    EXPECT_TRUE(loader.loadFromDirectory(inDir.string(), targets, &report, strictOpts).ok);
    const dsa::LopHocPhan* it001Reloaded = courseStore.findClass("IT001.O11");
    EXPECT_TRUE(it001Reloaded != nullptr && it001Reloaded->waitlistSize == 2);
    EXPECT_TRUE(it001Reloaded != nullptr && it001Reloaded->waitlist->front()->mssv == "23520002");

    // Ngắt liên kết trước khi hủy để tránh double-free dù CourseStore có delete waitlist hay không
    detachWaitlists(courseStore);
    fs::remove_all(inDir, ec);

    if (gFailures == 0) {
        std::cout << "PASS: test_bulk_loader\n";
        return 0;
    }
    return 1;
}