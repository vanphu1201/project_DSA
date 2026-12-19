#pragma once

// Owner: Trần Gia Huy (HUY-04)
// Đọc và kiểm tra cú pháp/trường bắt buộc của 4 tệp JSON đầu vào; không chứa logic nghiệp vụ.

#include "core/models/Types.h"

#include <string>
#include <vector>

namespace dsa {

    struct CurriculumRecord {
        std::string maNganh;
        std::vector<std::string> maMonList;
    };

    struct LoadedDataset {
        std::vector<CurriculumRecord> curricula;
        std::vector<LopHocPhan> classes;
        std::vector<HoSoSinhVien> students;
        std::vector<QuyDinhTuongDuong> equivalences;

        void clear() {
            curricula.clear();
            classes.clear();
            students.clear();
            equivalences.clear();
        }
    };

    class JsonLoader {
    public:
        JsonLoader() = default;
        ~JsonLoader() = default;

        // Giữ đúng chữ ký starter của nhóm
        OperationResult validateInputDirectory(const std::string& inputDir) const;

        // Hàm dùng cho BulkLoader (HUY-05): đọc toàn bộ 4 tệp JSON vào outDataset.
        // Xóa sạch outDataset nếu có bất kỳ lỗi I/O, cú pháp hoặc schema nào.
        OperationResult loadInputDirectory(const std::string& inputDir,
            LoadedDataset& outDataset) const;
    };

}  // namespace dsa