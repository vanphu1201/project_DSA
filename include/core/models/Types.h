#pragma once

// Owner: Trần Văn Phú (Shared Contract — phối hợp cả nhóm khi thay đổi)

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace dsa {

class Waitlist;

enum class ClassStatus {
    OPEN,
    CLOSED
};

struct KhungGioHoc {
    int thu = 0;
    int tietBatDau = 0;
    int tietKetThuc = 0;
};

struct WaitlistNode {
    std::string mssv;
    std::string thoiDiemGhiDanh;
    WaitlistNode* prev = nullptr;
    WaitlistNode* next = nullptr;
};

struct LopHocPhan {
    std::string maLop;
    std::string maMon;
    std::string tenMon;
    std::string giangVien;
    std::string maKhoa;
    int tinChi = 0;
    int siSo = 0;
    int chiTieu = 0;
    std::vector<KhungGioHoc> lichHoc;
    ClassStatus trangThai = ClassStatus::OPEN;
    std::size_t waitlistSize = 0;
    Waitlist* waitlist = nullptr;
    std::vector<std::string> enrolledStudents;
};

struct WaitlistRegistration {
    std::string maLop;
    std::string thoiDiemGhiDanh;
};

struct HoSoSinhVien {
    std::string mssv;
    std::string hoTen;
    std::string maNganh;
    std::vector<std::string> monDaDat;
    std::vector<std::string> lopChinhThuc;
    std::vector<WaitlistRegistration> lopDangCho;
    int tongTinChi = 0;
    int gioiHanTinChi = 0;
    std::array<std::uint16_t, 7> tkb{};
};

struct QuyDinhTuongDuong {
    std::string maMonA;
    std::string maMonB;
};

struct OperationResult {
    bool ok = false;
    std::string code;
    std::string message;
};

struct OperationLogEntry {
    std::string actionType;
    std::string relatedId;
    std::string timestamp;
    std::string status;
    std::string detail;
};

}  // namespace dsa
