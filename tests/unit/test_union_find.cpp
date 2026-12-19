#include "core/structures/UnionFind.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

    int gFailures = 0;

    void expectTrue(bool cond, const char* expr, int line) {
        if (!cond) {
            std::cerr << "[FAIL] line " << line << ": " << expr << '\n';
            ++gFailures;
        }
    }

#define EXPECT_TRUE(expr) expectTrue((expr), #expr, __LINE__)

}  // namespace

int main() {
    using dsa::MergeSnapshot;
    using dsa::UnionFind;

    // 1. Bulk load 2 pha: bắc cầu, tự lặp, cặp trùng, mã không có trong danh mục
    const std::vector<std::string> valid = { "IT1001", "CS1001", "CE1001", "SE1001", "MA1001" };
    UnionFind uf;
    uf.initBulk(valid);
    EXPECT_TRUE(uf.isBulkInProgress());
    EXPECT_TRUE(uf.uniteRaw("IT1001", "CS1001"));
    EXPECT_TRUE(uf.uniteRaw("CS1001", "CE1001"));
    EXPECT_TRUE(!uf.uniteRaw("CE1001", "IT1001"));  // Trùng bắc cầu
    EXPECT_TRUE(!uf.uniteRaw("MA1001", "MA1001"));  // Tự lặp
    EXPECT_TRUE(!uf.uniteRaw("FAKE01", "IT1001"));  // Ngoài validCourses
    EXPECT_TRUE(uf.finalizeBulk());
    EXPECT_TRUE(!uf.isBulkInProgress());

    EXPECT_TRUE(uf.getGroupCount() == 3);
    EXPECT_TRUE(uf.isEquivalent("IT1001", "CE1001"));
    EXPECT_TRUE(!uf.isEquivalent("IT1001", "SE1001"));
    EXPECT_TRUE(uf.findRoot("IT1001") == uf.findRoot("CE1001"));
    EXPECT_TRUE((uf.getEquivalentGroup("CE1001") ==
        std::vector<std::string>{"CE1001", "CS1001", "IT1001"}));
    EXPECT_TRUE((uf.getEquivalentGroup("MA1001") == std::vector<std::string>{"MA1001"}));

    // 2. Truy vấn đọc không tự tạo nút mới
    EXPECT_TRUE(uf.findRoot("UNKNOWN").empty());
    EXPECT_TRUE(!uf.isEquivalent("UNKNOWN", "UNKNOWN"));
    EXPECT_TRUE(uf.getEquivalentGroup("UNKNOWN").empty());
    EXPECT_TRUE(uf.nodeCount() == 5);

    // 3. Thêm môn mới và gộp giữa phiên kèm MergeSnapshot
    EXPECT_TRUE(uf.registerCourse("AI1001"));
    EXPECT_TRUE(!uf.registerCourse("AI1001"));  // Trùng
    EXPECT_TRUE(uf.addEquivalence("SE1001", "AI1001"));

    MergeSnapshot snap;
    EXPECT_TRUE(uf.addEquivalenceWithSnapshot("IT1001", "SE1001", snap));
    EXPECT_TRUE((snap.groupA == std::vector<std::string>{"CE1001", "CS1001", "IT1001"}));
    EXPECT_TRUE((snap.groupB == std::vector<std::string>{"AI1001", "SE1001"}));
    EXPECT_TRUE((uf.getEquivalentGroup("AI1001") ==
        std::vector<std::string>{"AI1001", "CE1001", "CS1001", "IT1001", "SE1001"}));
    EXPECT_TRUE(uf.getGroupCount() == 2);

    // 4. Không cho gọi uniteRaw sau khi đã finalizeBulk
    EXPECT_TRUE(!uf.uniteRaw("MA1001", "IT1001"));

    if (gFailures == 0) {
        std::cout << "PASS: test_union_find\n";
        return 0;
    }
    return 1;
}