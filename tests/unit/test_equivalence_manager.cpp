#include "core/modules/EquivalenceManager.h"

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
    using dsa::BuildGroupsResult;
    using dsa::EquivalenceManager;
    using dsa::EquivalenceUpdateResult;
    using dsa::HistoricalConflictPair;
    using dsa::QuyDinhTuongDuong;

    EquivalenceManager em;
    const std::vector<std::string> validCourses = {
        " it1001 ", "CS1001", "CE1001", "SE1001", "IT1001", "MA1001", ""
    };
    const std::vector<QuyDinhTuongDuong> rules = {
        { "it1001", "cs1001" },
        { "CS1001", "ce1001" },
        { "CE1001", "IT1001" },   // Trùng bắc cầu
        { "CS1001", "IT1001" },   // Đảo ngược
        { "MA1001", " ma1001 " }, // Tự lặp
        { "FAKE01", "IT1001" }    // Mã không hợp lệ
    };

    const BuildGroupsResult build = em.buildGroups(validCourses, rules);
    EXPECT_TRUE(build.validCourseCount == 5);
    EXPECT_TRUE(build.appliedRuleCount == 2);
    EXPECT_TRUE(build.skippedInvalidCount == 1);
    EXPECT_TRUE(build.skippedDuplicateCount == 3);
    EXPECT_TRUE(build.groupCount == 3);
    EXPECT_TRUE(em.getOriginalRules().size() == 2);

    // Chuẩn hóa chữ thường & khoảng trắng
    EXPECT_TRUE(em.isEquivalent(" it1001 ", "ce1001"));
    EXPECT_TRUE(!em.isEquivalent("FAKE01", "IT1001"));
    EXPECT_TRUE((em.getEquivalentGroup("it1001") ==
        std::vector<std::string>{"CE1001", "CS1001", "IT1001"}));
    EXPECT_TRUE(em.getEquivalentGroup("FAKE01").empty());

    // Chặn đăng ký trùng với hồ sơ sinh viên
    const std::vector<std::string> svCourses = { "MA1001", "IT1001" };
    std::string conflict;
    EXPECT_TRUE(em.hasEquivalentConflict("CE1001", svCourses, &conflict));
    EXPECT_TRUE(conflict == "IT1001");
    EXPECT_TRUE(!em.hasEquivalentConflict("SE1001", svCourses, &conflict));
    EXPECT_TRUE(conflict.empty());
    EXPECT_TRUE(!em.hasEquivalentConflict("FAKE01", svCourses, &conflict));

    // Thêm quy định giữa phiên: chặn mã sai, tự lặp, trùng
    EquivalenceUpdateResult rInvalid = em.addEquivalenceDetailed("NOPE99", "IT1001");
    EXPECT_TRUE(!rInvalid.result.ok);
    EXPECT_TRUE(rInvalid.result.code == "INVALID_COURSE");
    EXPECT_TRUE(!rInvalid.merged);

    EquivalenceUpdateResult rSelf = em.addEquivalenceDetailed("SE1001", "se1001");
    EXPECT_TRUE(!rSelf.result.ok);
    EXPECT_TRUE(rSelf.result.code == "SELF_LOOP");

    EquivalenceUpdateResult rDup = em.addEquivalenceDetailed("CE1001", "IT1001");
    EXPECT_TRUE(!rDup.result.ok);
    EXPECT_TRUE(rDup.result.code == "ALREADY_EQUIVALENT");

    // Đăng ký môn mới giữa phiên & gộp nhóm + hậu kiểm xung đột lịch sử (HUY-03)
    EXPECT_TRUE(em.registerCourse("ai1001"));
    EXPECT_TRUE(em.isValidCourse("AI1001"));
    EXPECT_TRUE(em.addEquivalence("SE1001", "AI1001"));

    EquivalenceUpdateResult rMerge = em.addEquivalenceDetailed("IT1001", "SE1001");
    EXPECT_TRUE(rMerge.result.ok);
    EXPECT_TRUE(rMerge.merged);
    EXPECT_TRUE(rMerge.result.code == "MERGED");
    EXPECT_TRUE(em.getOriginalRules().size() == 4);

    // Sinh viên có cả IT1001 (nhóm A cũ) và AI1001 (nhóm B cũ) -> phát hiện xung đột
    HistoricalConflictPair pair;
    EXPECT_TRUE(EquivalenceManager::detectMergeConflict({ "IT1001", "AI1001" }, rMerge.snapshot, &pair));
    EXPECT_TRUE(pair.courseInGroupA == "IT1001");
    EXPECT_TRUE(pair.courseInGroupB == "AI1001");

    // Sinh viên chỉ có 2 môn CÙNG nhóm A cũ -> KHÔNG phải xung đột do lần gộp này tạo ra
    EXPECT_TRUE(!EquivalenceManager::detectMergeConflict({ "IT1001", "CS1001" }, rMerge.snapshot, &pair));

    if (gFailures == 0) {
        std::cout << "PASS: test_equivalence_manager\n";
        return 0;
    }
    return 1;
}