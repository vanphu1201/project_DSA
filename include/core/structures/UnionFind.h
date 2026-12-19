#pragma once

// Owner: Trần Gia Huy (HUY-01)

#include "core/structures/HashTable.h"

#include <cstddef>
#include <string>
#include <vector>

namespace dsa {

    // Lưu hai nhóm TRƯỚC KHI gộp để EquivalenceManager / Bộ điều phối (HUY-03)
    // hậu kiểm xung đột lịch sử mà không phải quét toàn bộ bên trong DSU.
    struct MergeSnapshot {
        std::vector<std::string> groupA;  // Nhóm giữ gốc (newRoot)
        std::vector<std::string> groupB;  // Nhóm bị gộp vào (oldRoot)
        std::string newRoot;
        std::string oldRoot;
    };

    class UnionFind {
    public:
        UnionFind() = default;
        ~UnionFind() = default;

        // HashTable không cho copy nên UnionFind cũng chỉ cho move (tránh copy nhầm 100k môn).
        UnionFind(const UnionFind&) = delete;
        UnionFind& operator=(const UnionFind&) = delete;
        UnionFind(UnionFind&&) noexcept = default;
        UnionFind& operator=(UnionFind&&) noexcept = default;

        // --- 4 hàm đúng chữ ký starter của nhóm (HUY-01) ---
        std::string findRoot(const std::string& maMon);
        bool isEquivalent(const std::string& maMonA, const std::string& maMonB);
        std::vector<std::string> getEquivalentGroup(const std::string& maMon);
        bool addEquivalence(const std::string& maMonA, const std::string& maMonB);

        // --- Hàm mở rộng phục vụ HUY-02, HUY-03 & Bulk Load 2 pha (D3 Mục 4.3 Bước 2) ---
        bool addEquivalenceWithSnapshot(const std::string& maMonA,
            const std::string& maMonB,
            MergeSnapshot& outSnapshot);
        bool registerCourse(const std::string& maMon);
        bool contains(const std::string& maMon) const;
        void reserve(std::size_t expectedCount);
        void clear();

        // Bulk Load 2 pha: initBulk -> gọi uniteRaw cho các cặp hợp lệ -> finalizeBulk
        void initBulk(const std::vector<std::string>& validCourses);
        bool uniteRaw(const std::string& maMonA, const std::string& maMonB);
        bool finalizeBulk();

        int getGroupCount() const;
        std::size_t nodeCount() const;
        bool isBulkInProgress() const;

    private:
        int ensureNode(const std::string& maMon);
        int findRootId(int x);
        bool uniteById(int idA, int idB, MergeSnapshot* outSnapshot);
        static std::vector<std::string> mergeSorted(
            const std::vector<std::string>& a,
            const std::vector<std::string>& b);

        HashTable<int> courseToId_;                   // MaMon -> id (dùng lại PHU-01)
        std::vector<std::string> idToCourse_;         // id -> MaMon (để đổi rootId về chuỗi O(1))
        std::vector<int> parent_;                     // nút cha của id
        std::vector<int> size_;                       // kích thước nhóm (chỉ dùng tại root)
        std::vector<std::vector<std::string>> members_;  // danh sách A-Z (chỉ giữ tại root)
        int groupCount_ = 0;
        bool bulkInProgress_ = false;
    };

}  // namespace dsa