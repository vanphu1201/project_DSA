#pragma once

// Owner: Trần Gia Huy (HUY-05)
// Điều phối 5 bước Bulk Load trong Core; gọi hàm khởi tạo/chèn của từng module,
// không tự cài đặt thay DSA của thành viên khác.

#include "core/models/Types.h"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace dsa {

    class CourseStore;
    class StudentStore;
    class CurriculumStore;
    class CourseRangeIndex;
    class CourseGroupIndex;
    class PrefixSearch;
    class OverloadManager;
    class EquivalenceManager;
    class OperationLog;

    struct BulkLoadOptions {
        // false: giữ lượt chờ và ghi cảnh báo khi SV vừa học chính thức vừa chờ cùng/tương đương môn.
        // true: bỏ qua lượt chờ xung đột đó ngay khi nạp.
        bool dropConflictingWaitlist = false;
    };

    struct BulkLoadTargets {
        CourseStore* courseStore = nullptr;
        StudentStore* studentStore = nullptr;
        CurriculumStore* curriculumStore = nullptr;
        CourseRangeIndex* rangeIndex = nullptr;
        CourseGroupIndex* groupIndex = nullptr;
        PrefixSearch* prefixSearch = nullptr;
        OverloadManager* overloadManager = nullptr;
        EquivalenceManager* equivalenceManager = nullptr;
        OperationLog* operationLog = nullptr;

        // Tùy chọn: cấp phát/tái sử dụng Waitlist cho LopHocPhan (vd: RegistrationSystem::getOrCreateWaitlist).
        // Nếu để trống và lop.waitlist == nullptr, BulkLoader sẽ dùng `new Waitlist()`.
        // Cần bảo đảm CourseStore (hoặc caller) chịu trách nhiệm giải phóng Waitlist* khi xóa/hủy.
        std::function<Waitlist* (LopHocPhan&)> ensureWaitlist;

        // Tùy chọn: cập nhật bitmask TKB bằng ScheduleBitmask thật của nhóm.
        // Nếu để trống, BulkLoader dùng helper dự phòng trên sv.tkb (thu 2..8 -> 0..6, tiet 1..16 -> bit 0..15).
        std::function<bool(HoSoSinhVien&, const std::vector<KhungGioHoc>&)> addSchedule;
    };

    struct BulkLoadReport {
        std::size_t curriculumCount = 0;
        std::size_t validCourseCount = 0;
        std::size_t classCount = 0;
        std::size_t studentCount = 0;
        std::size_t rawWaitlistCount = 0;
        std::size_t enqueuedWaitlistCount = 0;
        std::size_t overloadedClassCount = 0;
        std::size_t appliedEquivalenceRules = 0;
        std::size_t skippedInvalidEquivalenceRules = 0;
        std::size_t skippedDuplicateEquivalenceRules = 0;
        std::vector<std::string> warnings;
    };

    class BulkLoader {
    public:
        BulkLoader() = default;
        ~BulkLoader() = default;

        // Giữ đúng chữ ký starter của nhóm
        OperationResult loadFromDirectory(const std::string& inputDir);

        // Điều phối trọn vẹn 5 bước:
        // 1. Đếm quy mô, gom tập MaMon hợp lệ (không lấy từ quy_dinh_tuong_duong.json) và reserve bảng băm
        // 2. Nạp CTĐT và chạy EquivalenceManager::buildGroups
        // 3. Nạp N lớp vào CourseStore (MC1), gắn con trỏ vào RangeIndex (MC2a), GroupIndex và PrefixSearch (YC3)
        // 4. Nạp StudentStore, đồng bộ siSo/tongTinChi/tkb[7], sau đó cập nhật khả dụng trên PrefixSearch
        // 5. Gom & sắp FIFO lượt chờ (đồng hạng xét MSSV), dựng Waitlist, cuối cùng nạp OverloadManager (MC2b)
        OperationResult loadFromDirectory(const std::string& inputDir,
            const BulkLoadTargets& targets,
            BulkLoadReport* outReport = nullptr,
            const BulkLoadOptions& options = {});
    };

}  // namespace dsa