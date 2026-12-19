#include "persistence/JsonLoader.h"
#include "persistence/JsonWriter.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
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
        std::ostringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }

    void seedValidInputs(const fs::path& dir) {
        fs::create_directories(dir);
        writeRawFile(dir / "ctdt.json", R"({
  "curricula": [
    { "maNganh": "CNTT", "maMonList": ["IT001", "IT003", "MA001"] }
  ]
})");
        writeRawFile(dir / "lop_hoc_phan.json", R"({
  "classes": [
    {
      "maLop": "IT001.O11",
      "maMon": "IT001",
      "tenMon": "Nhập môn lập trình",
      "giangVien": "Nguyen Van A",
      "maKhoa": "CNTT",
      "tinChi": 4,
      "siSo": 1,
      "chiTieu": 2,
      "trangThai": "OPEN",
      "lichHoc": [{ "thu": 2, "tietBatDau": 1, "tietKetThuc": 3 }]
    }
  ]
})");
        writeRawFile(dir / "ho_so_sv.json", R"({
  "students": [
    {
      "mssv": "23520001",
      "hoTen": "Nguyễn Minh \"An\"",
      "maNganh": "CNTT",
      "monDaDat": ["MA001"],
      "lopChinhThuc": ["IT001.O11"],
      "lopDangCho": [
        { "maLop": "IT001.O11", "thoiDiemGhiDanh": "2026-12-18T08:00:00" }
      ],
      "gioiHanTinChi": 20
    }
  ]
})");
        writeRawFile(dir / "quy_dinh_tuong_duong.json", R"({
  "equivalences": [
    { "maMonA": "IT001", "maMonB": "CSC101" }
  ]
})");
    }

}  // namespace

int main() {
    using dsa::ClassStatus;
    using dsa::ExportClassRecord;
    using dsa::ExportPayload;
    using dsa::HoSoSinhVien;
    using dsa::JsonLoader;
    using dsa::JsonWriter;
    using dsa::LoadedDataset;
    using dsa::OperationLogEntry;
    using dsa::OperationResult;
    using dsa::RegistrationStatusRecord;

    const fs::path baseDir = fs::temp_directory_path() / "dsa_json_io_test";
    std::error_code ec;
    fs::remove_all(baseDir, ec);

    JsonLoader loader;
    JsonWriter writer;

    // 1. Thư mục không tồn tại
    EXPECT_TRUE(loader.validateInputDirectory((baseDir / "missing").string()).code == "DIR_NOT_FOUND");

    // 2. Đọc đủ 4 tệp JSON hợp lệ
    const fs::path inDir = baseDir / "in_valid";
    seedValidInputs(inDir);

    LoadedDataset loaded;
    OperationResult res = loader.loadInputDirectory(inDir.string(), loaded);
    EXPECT_TRUE(res.ok);
    EXPECT_TRUE(loaded.curricula.size() == 1);
    EXPECT_TRUE(loaded.classes.size() == 1 && loaded.classes[0].trangThai == ClassStatus::OPEN);
    EXPECT_TRUE(loaded.classes[0].tenMon == "Nhập môn lập trình");
    EXPECT_TRUE(loaded.students.size() == 1 && loaded.students[0].hoTen == "Nguyễn Minh \"An\"");
    EXPECT_TRUE(loaded.students[0].lopDangCho.size() == 1);
    EXPECT_TRUE(loaded.equivalences.size() == 1 && loaded.equivalences[0].maMonB == "CSC101");
    EXPECT_TRUE(loader.validateInputDirectory(inDir.string()).ok);

    // 3. Thiếu 1 tệp đầu vào
    const fs::path missingFileDir = baseDir / "in_missing_file";
    seedValidInputs(missingFileDir);
    fs::remove(missingFileDir / "quy_dinh_tuong_duong.json", ec);
    EXPECT_TRUE(loader.loadInputDirectory(missingFileDir.string(), loaded).code == "FILE_NOT_FOUND");
    EXPECT_TRUE(loaded.classes.empty());

    // 4. Lỗi cú pháp JSON (dấu phẩy thừa)
    const fs::path badSyntaxDir = baseDir / "in_bad_syntax";
    seedValidInputs(badSyntaxDir);
    writeRawFile(badSyntaxDir / "quy_dinh_tuong_duong.json", R"({ "equivalences": [,] })");
    EXPECT_TRUE(loader.loadInputDirectory(badSyntaxDir.string(), loaded).code == "PARSE_ERROR");

    // 5. Sai kiểu dữ liệu (tinChi là chuỗi)
    const fs::path badTypeDir = baseDir / "in_bad_type";
    seedValidInputs(badTypeDir);
    writeRawFile(badTypeDir / "lop_hoc_phan.json", R"({
  "classes": [{
    "maLop": "IT001.O11", "maMon": "IT001", "tenMon": "A", "giangVien": "B", "maKhoa": "CNTT",
    "tinChi": "4", "siSo": 0, "chiTieu": 1, "trangThai": "OPEN", "lichHoc": []
  }]
})");
    EXPECT_TRUE(loader.loadInputDirectory(badTypeDir.string(), loaded).code == "SCHEMA_ERROR");

    // 6. Thiếu trường bắt buộc / trạng thái sai
    const fs::path badStatusDir = baseDir / "in_bad_status";
    seedValidInputs(badStatusDir);
    writeRawFile(badStatusDir / "lop_hoc_phan.json", R"({
  "classes": [{
    "maLop": "IT001.O11", "maMon": "IT001", "tenMon": "A", "giangVien": "B", "maKhoa": "CNTT",
    "tinChi": 4, "siSo": 0, "chiTieu": 1, "trangThai": "PENDING", "lichHoc": []
  }]
})");
    EXPECT_TRUE(loader.loadInputDirectory(badStatusDir.string(), loaded).code == "SCHEMA_ERROR");

    // 7. Xuất đủ 5 tệp JSON + đọc ngược lại (round-trip)
    EXPECT_TRUE(writer.exportOutputDirectory((baseDir / "out_empty").string()).code == "NO_DATA");

    EXPECT_TRUE(loader.loadInputDirectory(inDir.string(), loaded).ok);
    loaded.classes[0].enrolledStudents.push_back("23520001");
    loaded.students[0].tongTinChi = 4;

    const std::vector<ExportClassRecord> expClasses = {
        { &loaded.classes[0],{ { "23520002", "2026-12-19T09:00:00" } } }
    };
    const std::vector<const HoSoSinhVien*> expStudents = { &loaded.students[0] };
    const std::vector<RegistrationStatusRecord> expRegs = {
        { "23520001", "IT001.O11", "ENROLLED", "2026-12-19T08:30:00" }
    };
    const std::vector<OperationLogEntry> expLogs = {
        { "REGISTER", "IT001.O11", "2026-12-19T08:30:00", "OK", "Enrolled 23520001" }
    };

    ExportPayload payload;
    payload.classes = &expClasses;
    payload.students = &expStudents;
    payload.equivalences = &loaded.equivalences;
    payload.registrations = &expRegs;
    payload.logs = &expLogs;

    const fs::path outDir = baseDir / "out_valid";
    EXPECT_TRUE(writer.exportOutputDirectory(outDir.string(), payload).ok);
    EXPECT_TRUE(fs::exists(outDir / "lop_hoc_phan_cap_nhat.json"));
    EXPECT_TRUE(fs::exists(outDir / "ho_so_sv_cap_nhat.json"));
    EXPECT_TRUE(fs::exists(outDir / "tuong_duong_cap_nhat.json"));
    EXPECT_TRUE(fs::exists(outDir / "trang_thai_dang_ky.json"));
    EXPECT_TRUE(fs::exists(outDir / "nhat_ky_thao_tac.json"));

    const std::string regsText = readRawFile(outDir / "trang_thai_dang_ky.json");
    const std::string logsText = readRawFile(outDir / "nhat_ky_thao_tac.json");
    EXPECT_TRUE(regsText.find("ENROLLED") != std::string::npos);
    EXPECT_TRUE(logsText.find("Enrolled 23520001") != std::string::npos);

    // Chép 3 file output + ctdt.json vào thư mục mới để xác nhận JsonLoader đọc lại ngon
    const fs::path reloadDir = baseDir / "reload";
    fs::create_directories(reloadDir);
    fs::copy_file(inDir / "ctdt.json", reloadDir / "ctdt.json");
    fs::copy_file(outDir / "lop_hoc_phan_cap_nhat.json", reloadDir / "lop_hoc_phan.json");
    fs::copy_file(outDir / "ho_so_sv_cap_nhat.json", reloadDir / "ho_so_sv.json");
    fs::copy_file(outDir / "tuong_duong_cap_nhat.json", reloadDir / "quy_dinh_tuong_duong.json");

    LoadedDataset reloaded;
    EXPECT_TRUE(loader.loadInputDirectory(reloadDir.string(), reloaded).ok);
    EXPECT_TRUE(reloaded.students[0].tongTinChi == 4);
    EXPECT_TRUE(reloaded.students[0].hoTen == "Nguyễn Minh \"An\"");

    fs::remove_all(baseDir, ec);

    if (gFailures == 0) {
        std::cout << "PASS: test_json_io\n";
        return 0;
    }
    return 1;
}