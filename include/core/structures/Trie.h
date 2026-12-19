#pragma once

// Owner: Trần Thành Công (CON-01)

#include "core/models/Types.h"

#include <cstddef>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace dsa {

class Trie {
public:
    Trie();
    ~Trie();

    // Không cho phép copy mặc định để tránh double-free các nút TrieNode
    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    // Chèn bản ghi lớp (không sở hữu, không delete lop)
    bool insert(const std::string& key, LopHocPhan* lop);

    // Xóa lớp theo maLop và thu hồi các nút nhánh rỗng
    bool remove(const std::string& maLop);

    // Gợi ý tối đa limit lớp OPEN còn chỗ khớp tiền tố theo thứ tự từ điển
    std::vector<LopHocPhan*> searchPrefix(const std::string& prefix, std::size_t limit) const;

    // Đồng bộ lại bộ đếm soLopKhaDung dọc đường đi sau khi sĩ số/trạng thái lớp thay đổi
    void updateAvailability(const std::string& maLop);

    // Hỗ trợ kiểm thử (Unit Test) và theo dõi trạng thái
    std::size_t size() const { return maLopToKey_.size(); }
    int availableCount() const { return root_ ? root_->soLopKhaDung : 0; }

private:
    struct TrieEntry {
        LopHocPhan* lop = nullptr;
        bool wasAvailable = false;
    };

    struct TrieNode {
        std::map<char, TrieNode*> children;
        std::map<std::string, TrieEntry> entries; // Sắp xếp theo mã lớp để xuất đúng thứ tự từ điển
        int soLopKhaDung = 0;                     // Số lớp OPEN còn chỗ trong cây con này
    };

    TrieNode* root_ = nullptr;
    std::unordered_map<std::string, std::string> maLopToKey_; // Ánh xạ maLop -> khóa đã chuẩn hóa

    static std::string normalizeKey(const std::string& raw);
    static bool isAvailable(const LopHocPhan* lop);
    static void clearNode(TrieNode* node);

    void updatePathCounter(const std::string& normKey, int delta);
    bool removeRecursive(TrieNode* node,
                         const std::string& normKey,
                         std::size_t depth,
                         const std::string& maLop,
                         bool& removed,
                         bool& wasAvail);
    void collectPrefix(const TrieNode* node,
                       std::size_t limit,
                       std::vector<LopHocPhan*>& results) const;
};

}  // namespace dsa