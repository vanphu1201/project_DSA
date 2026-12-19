#pragma once

// Owner: Trần Gia Huy (HUY-01, HUY-02, HUY-03 — YC5)

#include "core/models/Types.h"
#include "core/structures/UnionFind.h"

#include <cstddef>
#include <string>
#include <vector>

namespace dsa {

    // Kết quả khởi tạo hàng loạt (HUY-05 gọi ở Bước 2 Bulk Load)
    struct BuildGroupsResult {
        std::size_t validCourseCount = 0;
        std::size_t appliedRuleCount = 0;
        std::size_t skippedInvalidCount = 0;
        std::size_t skippedDuplicateCount = 0;
        int groupCount = 0;
        std::vector<std::string> warnings;
    };

    // Kết quả chi tiết khi bổ sung quy định tương đương giữa phiên (HUY-02, HUY-03)
    struct EquivalenceUpdateResult {
        OperationResult result;
        bool merged = false;
        MergeSnapshot snapshot;  // Chỉ có dữ liệu khi merged == true
    };

    // Cặp học phần gây xung đột lịch sử sau khi gộp 2 nhóm cũ
    struct HistoricalConflictPair {
        std::string courseInGroupA;
        std::string courseInGroupB;
    };

    class EquivalenceManager {
    public:
        EquivalenceManager() = default;
        ~EquivalenceManager() = default;

        // UnionFind chứa HashTable (không copy được) nên chỉ cho move
        EquivalenceManager(const EquivalenceManager&) = delete;
        EquivalenceManager& operator=(const EquivalenceManager&) = delete;
        EquivalenceManager(EquivalenceManager&&) noexcept = default;
        EquivalenceManager& operator=(EquivalenceManager&&) noexcept = default;

        // --- 5 hàm đúng chữ ký starter của nhóm ---
        std::string findRoot(const std::string& maMon);
        bool isEquivalent(const std::string& maMonA, const std::string& maMonB);
        std::vector<std::string> getEquivalentGroup(const std::string& maMon);
        bool addEquivalence(const std::string& maMonA, const std::string& maMonB);
        const std::vector<QuyDinhTuongDuong>& getOriginalRules() const;

        // --- Hàm mở rộng phục vụ Bulk Load, YC2/YC1/YC4 và hậu kiểm xung đột (HUY-03) ---
        // validCourses: hợp từ ctdt.json, lop_hoc_phan.json và môn đã đạt trong ho_so_sv.json
        // (TUYỆT ĐỐI không gom từ quy_dinh_tuong_duong.json).
        BuildGroupsResult buildGroups(const std::vector<std::string>& validCourses,
            const std::vector<QuyDinhTuongDuong>& rules);

        // Đăng ký thêm 1 mã môn hợp lệ mới khi Phòng Đào tạo mở lớp mới giữa phiên
        bool registerCourse(const std::string& maMon);
        bool isValidCourse(const std::string& maMon) const;

        // Thêm cặp tương đương có mã lỗi rõ ràng + ảnh chụp 2 nhóm trước khi gộp
        EquivalenceUpdateResult addEquivalenceDetailed(const std::string& maMonA,
            const std::string& maMonB);

        // Kiểm tra targetMaMon có chung nhóm với bất kỳ môn nào trong studentCourses không
        // Lưu ý: trả false nếu targetMaMon không hợp lệ (nơi gọi cần check isValidCourse nếu muốn tách lỗi)
        bool hasEquivalentConflict(const std::string& targetMaMon,
            const std::vector<std::string>& studentCourses,
            std::string* outConflictCourse = nullptr);

        // Helper thuần (không chạm StudentStore/CourseStore) giúp Bộ điều phối (HUY-03)
        // phát hiện 1 sinh viên có đồng thời môn thuộc groupA và groupB sau khi gộp.
        static bool detectMergeConflict(const std::vector<std::string>& studentCourses,
            const MergeSnapshot& snapshot,
            HistoricalConflictPair* outPair = nullptr);

        static std::string normalizeCode(const std::string& raw);

        void clear();
        int getGroupCount() const;
        std::size_t validCourseCount() const;

    private:
        UnionFind uf_;
        std::vector<QuyDinhTuongDuong> originalRules_;
    };

}  // namespace dsa