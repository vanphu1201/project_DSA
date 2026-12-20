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
#include "persistence/JsonWriter.h"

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

    std::string readRawFile(const fs::path& path) {
        std::ifstream in(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in),
            std::istreambuf_iterator<char>());
    }

    void seedInputFixture(const fs::path& dir) {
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
      "giangVien": "A", "maKhoa": "CNTT", "tinChi": 4, "siSo": 1, "chiTieu": 1,
      "trangThai": "OPEN",
      "lichHoc": [{ "thu": 2, "tietBatDau": 1, "tietKetThuc": 3 }]
    },
    {
      "maLop": "SE101.O11", "maMon": "SE101", "tenMon": "Cong nghe phan mem",
      "giangVien": "B", "maKhoa": "KTPM", "tinChi": 3, "siSo": 0, "chiTieu": 2,
      "trangThai": "OPEN",
      "lichHoc": [{ "thu": 4, "tietBatDau": 1, "tietKetThuc": 3 }]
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
      "mssv": "23520002", "hoTen": "Binh", "maNganh": "CNTT",
      "monDaDat": [],
      "lopChinhThuc": [],
      "lopDangCho": [
        { "maLop": "IT001.O11", "thoiDiemGhiDanh": "2026-12-18T08:00:00" }
      ],
      "gioiHanTinChi": 20
    }
  ]
})");
        writeRawFile(dir / "quy_dinh_tuong_duong.json", R"({
  "equivalences": [
    { "maMonA": "IT001", "maMonB": "IT002" }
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
    const fs::path baseDir = fs::temp_directory_path() / "dsa_persistence_roundtrip_test";
    const fs::path inDir = baseDir / "input";
    const fs::path outDir = baseDir / "output";

    std::error_code ec;
    fs::remove_all(baseDir, ec);
    seedInputFixture(inDir);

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

    // 1. LOAD (BulkLoader)
    dsa::BulkLoader loader;
    dsa::BulkLoadReport report;
    EXPECT_TRUE(loader.loadFromDirectory(inDir.string(), targets, &report).ok);
    EXPECT_TRUE(eqManager.isEquivalent("IT001", "IT002"));

    // 2. OPERATION (thêm 1 quy định tương đương mới ở runtime)
    EXPECT_TRUE(eqManager.addEquivalence("IT002", "IT003"));
    EXPECT_TRUE(eqManager.isEquivalent("IT001", "IT003"));

    // 3. SAVE (JsonWriter xuất đủ 5 file output)
    // 3. SAVE (JsonWriter xuất đủ 5 file output qua ExportPayload)
    std::vector<dsa::ExportClassRecord> expClasses;
    courseStore.forEach([&](const std::string&, dsa::LopHocPhan* lop) {
        if (lop == nullptr) return;
        dsa::ExportClassRecord rec;
        rec.lop = lop;
        if (lop->waitlist != nullptr) {
            for (const auto& w : lop->waitlist->getWaitingStudents()) {
                rec.waitlist.push_back({ w.mssv, w.thoiDiemGhiDanh });
            }
        }
        expClasses.push_back(std::move(rec));
        });

    std::vector<const dsa::HoSoSinhVien*> expStudents;
    studentStore.forEach([&](const std::string&, dsa::HoSoSinhVien* sv) {
        if (sv != nullptr) {
            expStudents.push_back(sv);
        }
        });

    const std::vector<dsa::QuyDinhTuongDuong> expEquivalences = {
        { "IT001", "IT002" },
        { "IT002", "IT003" }
    };
    const std::vector<dsa::RegistrationStatusRecord> expRegs = {
        { "23520001", "IT001.O11", "ENROLLED", "2026-12-20T09:00:00" },
        { "23520002", "IT001.O11", "WAITING", "2026-12-18T08:00:00" }
    };

    dsa::ExportPayload payload;
    payload.classes = &expClasses;
    payload.students = &expStudents;
    payload.equivalences = &expEquivalences;
    payload.registrations = &expRegs;
    payload.logs = &opLog.entries();

    dsa::JsonWriter writer;
    const dsa::OperationResult saveRes =
        writer.exportOutputDirectory(outDir.string(), payload);
    EXPECT_TRUE(saveRes.ok);

    // Kiểm tra đủ 5 file JSON output chuẩn theo D3
    const fs::path fClasses = outDir / "lop_hoc_phan_cap_nhat.json";
    const fs::path fStudents = outDir / "ho_so_sv_cap_nhat.json";
    const fs::path fEquiv = outDir / "tuong_duong_cap_nhat.json";
    const fs::path fStatus = outDir / "trang_thai_dang_ky.json";
    const fs::path fLog = outDir / "nhat_ky_thao_tac.json";

    EXPECT_TRUE(fs::exists(fClasses) && !readRawFile(fClasses).empty());
    EXPECT_TRUE(fs::exists(fStudents) && !readRawFile(fStudents).empty());
    EXPECT_TRUE(fs::exists(fEquiv) && readRawFile(fEquiv).find("IT003") != std::string::npos);
    EXPECT_TRUE(fs::exists(fStatus) && readRawFile(fStatus).find("ENROLLED") != std::string::npos);
    EXPECT_TRUE(fs::exists(fLog) && readRawFile(fLog).find("BULK_LOAD") != std::string::npos);

    detachWaitlists(courseStore);
    fs::remove_all(baseDir, ec);

    if (gFailures == 0) {
        std::cout << "PASS: test_persistence_roundtrip\n";
        return 0;
    }
    return 1;
}