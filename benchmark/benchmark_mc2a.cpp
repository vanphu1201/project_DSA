#include "core/models/Types.h"
#include "core/modules/CourseRangeIndex.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

// Owner: Cao Chí Tường (TUO-06 — Benchmark MC2a so với quét tuyến tính + sắp xếp)
// Quy chuẩn theo D2/D3:
// - 2 mốc quy mô cách nhau 10 lần: 10.000 và 100.000 lớp học phần.
// - Cùng seed, cùng dữ liệu (nhiều lớp cùng maMon, trộn OPEN & CLOSED), cùng tập truy vấn.
// - Đo thuần trong C++ bằng std::chrono::steady_clock, không tính sinh dữ liệu hay I/O.

namespace {

using Clock = std::chrono::steady_clock;

struct RangeQueryCase {
    std::string startCode;
    std::string endCode;
};

struct QueryGroupStats {
    std::string label;
    std::size_t queryCount = 0;
    std::size_t totalResults = 0;
    double linearMs = 0.0;
    double mapMs = 0.0;
};

struct CsvRow {
    std::size_t classCount = 0;
    std::size_t queriesPerGroup = 0;
    std::uint32_t seed = 0;
    std::string queryGroup;
    std::size_t queries = 0;
    std::size_t totalResults = 0;
    double avgResultsPerQuery = 0.0;
    double buildMs = 0.0;
    double linearMs = 0.0;
    double mapMs = 0.0;
    double mapAvgUs = 0.0;
    double speedup = 0.0;
};

std::string formatCourseCode(std::size_t courseIdx) {
    std::ostringstream oss;
    oss << "CS" << std::setw(4) << std::setfill('0') << courseIdx;
    return oss.str();
}

std::string formatClassCode(const std::string& maMon, std::size_t classIdx) {
    std::ostringstream oss;
    oss << maMon << ".L" << std::setw(6) << std::setfill('0') << classIdx;
    return oss.str();
}

std::vector<dsa::LopHocPhan> generateDataset(std::size_t count,
                                             std::size_t courseDomain,
                                             std::mt19937& rng) {
    std::vector<dsa::LopHocPhan> classes;
    classes.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        dsa::LopHocPhan lop;
        const std::size_t courseIdx = i % courseDomain;
        lop.maMon = formatCourseCode(courseIdx);
        lop.maLop = formatClassCode(lop.maMon, i);
        lop.tenMon = "Mon hoc " + lop.maMon;
        lop.tinChi = 3;
        lop.siSo = 0;
        lop.chiTieu = 60;
        // Trộn ~80% OPEN và ~20% CLOSED (MC2a phải trả cả hai trạng thái)
        lop.trangThai = (i % 5 == 0) ? dsa::ClassStatus::CLOSED : dsa::ClassStatus::OPEN;
        classes.push_back(lop);
    }
    // Xáo trộn thứ tự để mô phỏng danh sách gốc chưa sắp xếp
    std::shuffle(classes.begin(), classes.end(), rng);
    return classes;
}

std::vector<RangeQueryCase> generateQueryGroup(std::size_t queryCount,
                                               std::size_t courseDomain,
                                               std::size_t spanCourses,
                                               bool emptyRange,
                                               std::mt19937& rng) {
    std::vector<RangeQueryCase> queries;
    queries.reserve(queryCount);
    if (emptyRange) {
        for (std::size_t i = 0; i < queryCount; ++i) {
            queries.push_back({"ZZ0000", "ZZ0050"});
        }
        return queries;
    }

    const std::size_t maxStart = (courseDomain > spanCourses) ? (courseDomain - spanCourses) : 0;
    std::uniform_int_distribution<std::size_t> dist(0, maxStart);
    for (std::size_t i = 0; i < queryCount; ++i) {
        const std::size_t startIdx = dist(rng);
        const std::size_t endIdx = startIdx + spanCourses - 1;
        queries.push_back({formatCourseCode(startIdx), formatCourseCode(endIdx)});
    }
    return queries;
}

std::vector<dsa::LopHocPhan*> linearRangeQuery(const std::vector<dsa::LopHocPhan*>& rawPtrs,
                                               const std::string& startCode,
                                               const std::string& endCode) {
    std::vector<dsa::LopHocPhan*> result;
    if (startCode.empty() || endCode.empty() || startCode > endCode) {
        return result;
    }

    for (dsa::LopHocPhan* lop : rawPtrs) {
        if (lop->maMon >= startCode && lop->maMon <= endCode) {
            result.push_back(lop);
        }
    }

    std::sort(result.begin(), result.end(), [](const dsa::LopHocPhan* a, const dsa::LopHocPhan* b) {
        if (a->maMon != b->maMon) {
            return a->maMon < b->maMon;
        }
        return a->maLop < b->maLop;
    });
    return result;
}

QueryGroupStats measureGroup(const std::string& label,
                             const std::vector<dsa::LopHocPhan*>& rawPtrs,
                             const dsa::CourseRangeIndex& rangeIndex,
                             const std::vector<RangeQueryCase>& queries) {
    // 1. Đối chứng logic trên tối đa 10 truy vấn mẫu trước khi bấm giờ (cùng số lượng & thứ tự)
    const std::size_t verifyCount = std::min<std::size_t>(queries.size(), 10);
    for (std::size_t i = 0; i < verifyCount; ++i) {
        const auto linearRes = linearRangeQuery(rawPtrs, queries[i].startCode, queries[i].endCode);
        const auto mapRes = rangeIndex.rangeQuery(queries[i].startCode, queries[i].endCode);
        assert(linearRes.size() == mapRes.size());
        for (std::size_t j = 0; j < linearRes.size(); ++j) {
            assert(linearRes[j] == mapRes[j]);
        }
    }

    // 2. Đo Linear Scan + Sort thuần
    volatile std::size_t linearTotal = 0;
    const auto tLinearStart = Clock::now();
    for (const RangeQueryCase& q : queries) {
        const auto res = linearRangeQuery(rawPtrs, q.startCode, q.endCode);
        linearTotal = linearTotal + res.size();
    }
    const auto tLinearEnd = Clock::now();

    // 3. Đo MC2a CourseRangeIndex::rangeQuery thuần
    volatile std::size_t mapTotal = 0;
    const auto tMapStart = Clock::now();
    for (const RangeQueryCase& q : queries) {
        const auto res = rangeIndex.rangeQuery(q.startCode, q.endCode);
        mapTotal = mapTotal + res.size();
    }
    const auto tMapEnd = Clock::now();

    const std::size_t linearCheck = linearTotal;
    const std::size_t mapCheck = mapTotal;
    assert(linearCheck == mapCheck);

    QueryGroupStats stats;
    stats.label = label;
    stats.queryCount = queries.size();
    stats.totalResults = mapCheck;
    stats.linearMs = std::chrono::duration<double, std::milli>(tLinearEnd - tLinearStart).count();
    stats.mapMs = std::chrono::duration<double, std::milli>(tMapEnd - tMapStart).count();
    return stats;
}

void runBenchmarkForScale(std::size_t classCount,
                          std::size_t queriesPerGroup,
                          std::uint32_t seed,
                          std::vector<CsvRow>& csvRows) {
    constexpr std::size_t kCourseDomain = 2000;
    std::mt19937 rng(seed);

    std::vector<dsa::LopHocPhan> storage = generateDataset(classCount, kCourseDomain, rng);
    std::vector<dsa::LopHocPhan*> rawPtrs;
    rawPtrs.reserve(storage.size());
    for (dsa::LopHocPhan& lop : storage) {
        rawPtrs.push_back(&lop);
    }

    // Đo thời gian dựng CourseRangeIndex (N lệnh insert)
    dsa::CourseRangeIndex rangeIndex;
    const auto tBuildStart = Clock::now();
    for (dsa::LopHocPhan* lop : rawPtrs) {
        assert(rangeIndex.insert(lop));
    }
    const auto tBuildEnd = Clock::now();
    const double buildMs =
        std::chrono::duration<double, std::milli>(tBuildEnd - tBuildStart).count();

    const auto qSingle = generateQueryGroup(queriesPerGroup, kCourseDomain, 1, false, rng);
    const auto qNarrow = generateQueryGroup(queriesPerGroup, kCourseDomain, 5, false, rng);
    const auto qMedium = generateQueryGroup(queriesPerGroup, kCourseDomain, 50, false, rng);
    const auto qEmpty = generateQueryGroup(queriesPerGroup, kCourseDomain, 0, true, rng);

    std::vector<QueryGroupStats> groups;
    groups.push_back(measureGroup("1 ma mon (start==end)", rawPtrs, rangeIndex, qSingle));
    groups.push_back(measureGroup("Khoang hep (5 mon)", rawPtrs, rangeIndex, qNarrow));
    groups.push_back(measureGroup("Khoang vua (50 mon)", rawPtrs, rangeIndex, qMedium));
    groups.push_back(measureGroup("Khoang rong (0 ket qua)", rawPtrs, rangeIndex, qEmpty));

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\n--- Quy mo N = " << classCount << " lop | " << queriesPerGroup
              << " truy van/nhom (seed=" << seed << ") ---\n";
    std::cout << "Thoi gian dung MC2a (N insert): " << buildMs << " ms\n";
    std::cout << std::left << std::setw(26) << "Loai truy van"
              << std::right << std::setw(12) << "TB KQ/TV"
              << std::setw(16) << "Linear+Sort(ms)"
              << std::setw(14) << "MC2a Map(ms)"
              << std::setw(14) << "MC2a TB(us)"
              << std::setw(12) << "Speedup"
              << "\n";
    std::cout << std::string(94, '-') << "\n";

    double sumLinearMs = 0.0;
    double sumMapMs = 0.0;
    std::size_t sumQueries = 0;
    std::size_t sumResults = 0;

    for (const QueryGroupStats& g : groups) {
        const double avgRes =
            static_cast<double>(g.totalResults) / static_cast<double>(g.queryCount);
        const double mapAvgUs = (g.mapMs * 1000.0) / static_cast<double>(g.queryCount);
        const double speedup = (g.mapMs > 0.0) ? (g.linearMs / g.mapMs) : 0.0;

        std::cout << std::left << std::setw(26) << g.label
                  << std::right << std::setw(12) << avgRes
                  << std::setw(16) << g.linearMs
                  << std::setw(14) << g.mapMs
                  << std::setw(14) << mapAvgUs
                  << std::setw(11) << speedup << "x\n";

        sumLinearMs += g.linearMs;
        sumMapMs += g.mapMs;
        sumQueries += g.queryCount;
        sumResults += g.totalResults;

        csvRows.push_back(CsvRow{
            classCount,
            queriesPerGroup,
            seed,
            g.label,
            g.queryCount,
            g.totalResults,
            avgRes,
            buildMs,
            g.linearMs,
            g.mapMs,
            mapAvgUs,
            speedup,
        });
    }

    const double totalAvgRes = static_cast<double>(sumResults) / static_cast<double>(sumQueries);
    const double totalMapAvgUs = (sumMapMs * 1000.0) / static_cast<double>(sumQueries);
    const double totalSpeedup = (sumMapMs > 0.0) ? (sumLinearMs / sumMapMs) : 0.0;

    csvRows.push_back(CsvRow{
        classCount,
        queriesPerGroup,
        seed,
        "TOTAL_800",
        sumQueries,
        sumResults,
        totalAvgRes,
        buildMs,
        sumLinearMs,
        sumMapMs,
        totalMapAvgUs,
        totalSpeedup,
    });

    std::cout << std::string(94, '-') << "\n";
    std::cout << std::left << std::setw(26) << "TONG HOP (800 truy van)"
              << std::right << std::setw(12) << totalAvgRes
              << std::setw(16) << sumLinearMs
              << std::setw(14) << sumMapMs
              << std::setw(14) << totalMapAvgUs
              << std::setw(11) << totalSpeedup << "x\n";
}

bool writeCsvResults(const std::string& csvPath, const std::vector<CsvRow>& rows) {
    std::ofstream csv(csvPath, std::ios::out | std::ios::trunc);
    if (!csv.is_open()) {
        return false;
    }

    csv << "N,queries_per_group,seed,query_group,queries,total_results,"
           "avg_results_per_query,build_ms,linear_ms,map_ms,map_avg_us,speedup\n";
    csv << std::fixed << std::setprecision(3);

    for (const CsvRow& r : rows) {
        csv << r.classCount << ","
            << r.queriesPerGroup << ","
            << r.seed << ","
            << r.queryGroup << ","
            << r.queries << ","
            << r.totalResults << ","
            << r.avgResultsPerQuery << ","
            << r.buildMs << ","
            << r.linearMs << ","
            << r.mapMs << ","
            << r.mapAvgUs << ","
            << r.speedup << "\n";
    }
    return csv.good();
}

}  // namespace

int main() {
    constexpr std::size_t kQueriesPerGroup = 200;
    constexpr std::uint32_t kSeed = 20261219;
    const std::string kCsvPath = "benchmark/mc2a_results.csv";

    std::cout << "=== Benchmark MC2a (CourseRangeIndex std::map) vs Linear Scan + Sort ===\n";
    std::vector<CsvRow> csvRows;
    csvRows.reserve(10);
    runBenchmarkForScale(10000, kQueriesPerGroup, kSeed, csvRows);
    runBenchmarkForScale(100000, kQueriesPerGroup, kSeed, csvRows);

    if (!writeCsvResults(kCsvPath, csvRows)) {
        std::cerr << "[ERROR] Khong the ghi file CSV ket qua: " << kCsvPath << "\n";
        return 1;
    }

    std::cout << "\n[DONE] MC2a benchmark hoan tat. Da xuat CSV: " << kCsvPath << "\n";
    return 0;
}
