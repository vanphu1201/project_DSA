#include "core/models/Types.h"
#include "core/repositories/CourseStore.h"

#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

// Owner: Trần Văn Phú (PHU-06 — Benchmark MC1 so với quét tuyến tính)
// Quy chuẩn theo D2/D3 & Mục 5.3:
// - 2 mốc quy mô cách nhau 10 lần: 10.000 và 100.000 lớp học phần.
// - Cùng seed, cùng dữ liệu, cùng chuỗi 10.000 truy vấn (80% tồn tại, 20% không tồn tại).
// - Đo thuần trong C++ bằng std::chrono::steady_clock, không tính I/O hay giao diện.

namespace {

using Clock = std::chrono::steady_clock;

std::vector<dsa::LopHocPhan> generateDataset(std::size_t count) {
    std::vector<dsa::LopHocPhan> classes;
    classes.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        dsa::LopHocPhan lop;
        const std::size_t courseIdx = i % 500;
        lop.maMon = "IT" + std::to_string(courseIdx);
        lop.maLop = lop.maMon + ".L" + std::to_string(i);
        lop.tenMon = "Mon hoc " + std::to_string(courseIdx);
        lop.tinChi = 3;
        lop.siSo = 0;
        lop.chiTieu = 60;
        lop.trangThai = dsa::ClassStatus::OPEN;
        classes.push_back(lop);
    }
    return classes;
}

std::vector<std::string> generateQueries(const std::vector<dsa::LopHocPhan>& dataset,
                                         std::size_t queryCount,
                                         std::mt19937& rng) {
    std::uniform_int_distribution<std::size_t> pickIndex(0, dataset.size() - 1);
    std::uniform_int_distribution<int> hitRoll(0, 99);

    std::vector<std::string> queries;
    queries.reserve(queryCount);
    for (std::size_t i = 0; i < queryCount; ++i) {
        if (hitRoll(rng) < 80) {
            queries.push_back(dataset[pickIndex(rng)].maLop);
        } else {
            queries.push_back("MISS_" + std::to_string(i));
        }
    }
    return queries;
}

struct BenchmarkRow {
    std::size_t n = 0;
    std::size_t ops = 0;
    std::uint32_t seed = 0;
    std::size_t hits = 0;
    double buildNoReserveMs = 0.0;
    double buildReserveMs = 0.0;
    double mc1QueryMs = 0.0;
    double mc1AvgNs = 0.0;
    double linearQueryMs = 0.0;
    double linearAvgNs = 0.0;
    double speedup = 0.0;
};

BenchmarkRow runBenchmarkForScale(std::size_t classCount, std::size_t queryCount, std::uint32_t seed) {
    std::mt19937 rng(seed);
    const std::vector<dsa::LopHocPhan> dataset = generateDataset(classCount);
    const std::vector<std::string> queries = generateQueries(dataset, queryCount, rng);

    // 1. Đo Bulk Insert KHÔNG gọi reserve()
    dsa::CourseStore storeNoReserve;
    const auto tInsNoResStart = Clock::now();
    for (const dsa::LopHocPhan& lop : dataset) {
        storeNoReserve.insertClass(lop);
    }
    const auto tInsNoResEnd = Clock::now();
    const double insNoResMs =
        std::chrono::duration<double, std::milli>(tInsNoResEnd - tInsNoResStart).count();

    // 2. Đo Bulk Insert CÓ gọi reserve(N)
    dsa::CourseStore storeWithReserve;
    const auto tInsResStart = Clock::now();
    storeWithReserve.reserve(classCount);
    for (const dsa::LopHocPhan& lop : dataset) {
        storeWithReserve.insertClass(lop);
    }
    const auto tInsResEnd = Clock::now();
    const double insResMs =
        std::chrono::duration<double, std::milli>(tInsResEnd - tInsResStart).count();

    // 3. Đo Linear Scan trên toàn bộ 10.000 truy vấn
    volatile std::size_t linearHits = 0;
    const auto tLinearStart = Clock::now();
    for (const std::string& key : queries) {
        for (const dsa::LopHocPhan& lop : dataset) {
            if (lop.maLop == key) {
                linearHits = linearHits + 1;
                break;
            }
        }
    }
    const auto tLinearEnd = Clock::now();
    const double linearMs =
        std::chrono::duration<double, std::milli>(tLinearEnd - tLinearStart).count();
    const double linearAvgNs =
        std::chrono::duration<double, std::nano>(tLinearEnd - tLinearStart).count() /
        static_cast<double>(queryCount);

    // 4. Đo MC1 CourseStore (HashTable) trên CÙNG 10.000 truy vấn
    volatile std::size_t hashHits = 0;
    const auto tHashStart = Clock::now();
    for (const std::string& key : queries) {
        if (storeWithReserve.findClass(key) != nullptr) {
            hashHits = hashHits + 1;
        }
    }
    const auto tHashEnd = Clock::now();
    const double hashMs =
        std::chrono::duration<double, std::milli>(tHashEnd - tHashStart).count();
    const double hashAvgNs =
        std::chrono::duration<double, std::nano>(tHashEnd - tHashStart).count() /
        static_cast<double>(queryCount);

    // Đảm bảo hai phương pháp trả về số kết quả tìm thấy giống hệt nhau
    const std::size_t hitsLinearCheck = linearHits;
    const std::size_t hitsHashCheck = hashHits;
    assert(hitsLinearCheck == hitsHashCheck);

    const double speedup = hashMs > 0.0 ? (linearMs / hashMs) : 0.0;

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\n--- Quy mo N = " << classCount << " lop | " << queryCount
              << " truy van (seed=" << seed << ") ---\n";
    std::cout << "So luong tim thay (hit):    " << hitsHashCheck << " / " << queryCount << "\n";
    std::cout << "Linear Scan tong / TB:      " << linearMs << " ms | " << linearAvgNs
              << " ns/truy van\n";
    std::cout << "MC1 HashTable tong / TB:    " << hashMs << " ms | " << hashAvgNs
              << " ns/truy van\n";
    std::cout << "He so tang toc (speedup):   " << speedup << "x\n";
    std::cout << "Bulk Insert (khong reserve):" << insNoResMs << " ms\n";
    std::cout << "Bulk Insert (co reserve):   " << insResMs << " ms\n";

    return BenchmarkRow{classCount, queryCount, seed,       hitsHashCheck,
                        insNoResMs, insResMs,   hashMs,     hashAvgNs,
                        linearMs,   linearAvgNs, speedup};
}

bool writeCsv(const std::string& path, const std::vector<BenchmarkRow>& rows) {
    std::ofstream out(path);
    if (!out.is_open()) {
        return false;
    }

    out << "N,ops,seed,hits,mc1_build_no_reserve_ms,mc1_build_reserve_ms,"
           "mc1_query_ms,mc1_avg_ns,linear_query_ms,linear_avg_ns,speedup\n";
    out << std::fixed << std::setprecision(3);
    for (const BenchmarkRow& r : rows) {
        out << r.n << "," << r.ops << "," << r.seed << "," << r.hits << ","
            << r.buildNoReserveMs << "," << r.buildReserveMs << "," << r.mc1QueryMs << ","
            << r.mc1AvgNs << "," << r.linearQueryMs << "," << r.linearAvgNs << "," << r.speedup
            << "\n";
    }
    return true;
}

}  // namespace

int main() {
    constexpr std::size_t kQueryCount = 10000;
    constexpr std::uint32_t kSeed = 20261219;
    const std::string csvPath = "benchmark/mc1_results.csv";

    std::cout << "=== Benchmark MC1 (CourseStore HashTable) vs Linear Scan ===\n";
    std::vector<BenchmarkRow> rows;
    rows.push_back(runBenchmarkForScale(10000, kQueryCount, kSeed));
    rows.push_back(runBenchmarkForScale(100000, kQueryCount, kSeed));

    if (!writeCsv(csvPath, rows)) {
        std::cerr << "[ERROR] Khong the ghi file CSV: " << csvPath << "\n";
        return 1;
    }
    std::cout << "\n[DONE] Da xuat ket qua CSV: " << csvPath << "\n";
    return 0;
}
