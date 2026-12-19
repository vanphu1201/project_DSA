#pragma once

// Owner: Trần Gia Huy (HUY-04)
// Xuất 5 tệp JSON cuối phiên và xử lý lỗi I/O; không tự xử lý nghiệp vụ và không lưu con trỏ/Heap/Trie.

#include "core/models/Types.h"

#include <string>
#include <vector>

namespace dsa {

    struct WaitlistSnapshotItem {
        std::string mssv;
        std::string thoiDiemGhiDanh;
    };

    // Dùng snapshot thuần để tầng Persistence không phụ thuộc chi tiết bên trong Waitlist.
    struct ExportClassRecord {
        const LopHocPhan* lop = nullptr;
        std::vector<WaitlistSnapshotItem> waitlist;
    };

    struct RegistrationStatusRecord {
        std::string mssv;
        std::string maLop;
        std::string trangThai;  // Ví dụ: "ENROLLED", "WAITING", "CANCELLED"
        std::string thoiDiem;
    };

    struct ExportPayload {
        const std::vector<ExportClassRecord>* classes = nullptr;
        const std::vector<const HoSoSinhVien*>* students = nullptr;
        const std::vector<QuyDinhTuongDuong>* equivalences = nullptr;
        const std::vector<RegistrationStatusRecord>* registrations = nullptr;
        const std::vector<OperationLogEntry>* logs = nullptr;
    };

    class JsonWriter {
    public:
        JsonWriter() = default;
        ~JsonWriter() = default;

        // Giữ đúng chữ ký starter của nhóm
        OperationResult exportOutputDirectory(const std::string& outputDir) const;

        // Xuất đủ 5 tệp JSON đầu ra theo Mục 7.5.2 D3.
        OperationResult exportOutputDirectory(const std::string& outputDir,
            const ExportPayload& payload) const;
    };

}  // namespace dsa