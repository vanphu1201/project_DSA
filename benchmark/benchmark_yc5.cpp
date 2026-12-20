#include "core/modules/EquivalenceManager.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

    using Clock = std::chrono::steady_clock;

    struct BenchmarkRow {
        std::size_t courseCount;
        std::size_t ruleCount;
        std::size_t queryCount;
        std::size_t groupCount;
        std::size_t equivalentHits;
        std::size_t groupReads;
        std::size_t sampleCount;
        double buildMs;
        double queryMs;
        double queryNsPerOp;
        double groupMs;
    };

    std::string makeCourseCode(std::size_t index) {
        return "IT" + std::to_string(100000 + index);
    }

    BenchmarkRow runBenchmark(std::size_t courseCount, std::size_t queryCount) {
        std::vector<std::string> courses;
        courses.reserve(courseCount);
        for (std::size_t i = 0; i < courseCount; ++i) {
            courses.push_back(makeCourseCode(i));
        }

        // Tạo các cặp quy định tương đương theo cụm (giống thực tế s ≈ 4 môn/nhóm)
        std::vector<dsa::QuyDinhTuongDuong> rules;
        rules.reserve(courseCount);
        for (std::size_t i = 0; i + 1 < courseCount; ++i) {
            if ((i % 4) != 3) {
                rules.push_back({ courses[i], courses[i + 1] });
            }
        }

        dsa::EquivalenceManager eqMgr;

        // 1. Đo Bulk Build (buildGroups: nạp V mã môn + E phép union + gom & sắp xếp members[])
        const auto tBuildStart = Clock::now();
        const dsa::BuildGroupsResult buildRes = eqMgr.buildGroups(courses, rules);
        const auto tBuildEnd = Clock::now();
        const double buildMs =
            std::chrono::duration<double, std::milli>(tBuildEnd - tBuildStart).count();

        // 2. Đo truy vấn isEquivalent (mô phỏng tải đọc >95% lúc mở cổng đăng ký)
        std::size_t equivalentHits = 0;
        const auto tQueryStart = Clock::now();
        for (std::size_t i = 0; i < queryCount; ++i) {
            const std::size_t a = i % courseCount;
            const std::size_t b = (i + 1) % courseCount;
            if (eqMgr.isEquivalent(courses[a], courses[b])) {
                ++equivalentHits;
            }
        }
        const auto tQueryEnd = Clock::now();
        const double queryMs =
            std::chrono::duration<double, std::milli>(tQueryEnd - tQueryStart).count();
        const double queryNsPerOp = (queryMs * 1e6) / static_cast<double>(queryCount);

        // 3. Đo lấy danh sách nhóm (getEquivalentGroup)
        std::size_t groupReads = 0;
        const std::size_t sampleCount = 10000;
        const auto tGroupStart = Clock::now();
        for (std::size_t i = 0; i < sampleCount; ++i) {
            const auto grp = eqMgr.getEquivalentGroup(courses[i % courseCount]);
            groupReads += grp.size();
        }
        const auto tGroupEnd = Clock::now();
        const double groupMs =
            std::chrono::duration<double, std::milli>(tGroupEnd - tGroupStart).count();

        std::cout << "=== YC5 Benchmark (V = " << courseCount
            << ", E = " << rules.size() << ") ===\n"
            << "  Groups formed       : " << buildRes.groupCount << '\n'
            << "  Bulk buildGroups    : " << std::fixed << std::setprecision(3)
            << buildMs << " ms\n"
            << "  isEquivalent x" << queryCount << " : " << queryMs << " ms ("
            << queryNsPerOp << " ns/op, hits=" << equivalentHits << ")\n"
            << "  getEquivalentGroup x" << sampleCount << " : " << groupMs
            << " ms (total members=" << groupReads << ")\n\n";

        return BenchmarkRow{
            courseCount,
            rules.size(),
            queryCount,
            static_cast<std::size_t>(buildRes.groupCount),
            equivalentHits,
            groupReads,
            sampleCount,
            buildMs,
            queryMs,
            queryNsPerOp,
            groupMs
        };
    }

    bool writeCsvResults(const std::string& csvPath,
                         const std::vector<BenchmarkRow>& rows) {
        std::ofstream csv(csvPath, std::ios::out | std::ios::trunc);
        if (!csv.is_open()) {
            return false;
        }

        csv << "V,E,query_count,group_count,equivalent_hits,group_reads,"
               "group_sample_count,build_ms,query_ms,query_ns_per_op,group_ms\n";
        csv << std::fixed << std::setprecision(3);
        for (const BenchmarkRow& row : rows) {
            csv << row.courseCount << "," << row.ruleCount << ","
                << row.queryCount << "," << row.groupCount << ","
                << row.equivalentHits << "," << row.groupReads << ","
                << row.sampleCount << "," << row.buildMs << ","
                << row.queryMs << "," << row.queryNsPerOp << ","
                << row.groupMs << "\n";
        }
        return csv.good();
    }

}  // namespace

int main() {
    std::vector<BenchmarkRow> rows;
    rows.reserve(2);
    rows.push_back(runBenchmark(10000, 100000));
    rows.push_back(runBenchmark(100000, 100000));

    const std::string csvPath = "benchmark/yc5_results.csv";
    if (!writeCsvResults(csvPath, rows)) {
        std::cerr << "[ERROR] Khong the ghi file CSV: " << csvPath << "\n";
        return 1;
    }
    std::cout << "Da xuat so lieu ra: " << csvPath << "\n";
    return 0;
}