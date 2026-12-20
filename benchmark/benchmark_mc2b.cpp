#include "core/modules/OverloadManager.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <fstream>
#include <random>
#include <string>
#include <utility>
#include <vector>

// Owner: Nguyễn Xuân Đồng (DON-06 — Benchmark MC2b so với quét tuyến tính)
// Quy chuẩn theo D2/D3:
// - 2 mốc quy mô cách nhau 10 lần: 10.000 và 100.000 lớp học phần.
// - Cùng seed, cùng dữ liệu, cùng chuỗi 10.000 thao tác xen kẽ max và update.
// - Đo thuần trong C++ bằng std::chrono::steady_clock, không tính I/O hay giao diện.

namespace {

using Clock = std::chrono::steady_clock;

struct ClassWaitlist {
    std::string maLop;
    std::size_t waitlistSize = 0;
};

enum class OpType {
    GetMax,
    Upsert
};

struct Operation {
    OpType type = OpType::GetMax;
    std::string maLop;
    std::size_t waitlistSize = 0;
};

struct BenchmarkRow {
    std::size_t classCount;
    std::size_t opCount;
    std::uint32_t seed;
    std::size_t maxOps;
    std::size_t updateOps;
    std::size_t removeZeroOps;
    double buildMs;
    double linearMs;
    double linearAvgNs;
    double heapMs;
    double heapAvgNs;
    double speedup;
    std::size_t activeCount;
    std::string lastMax;
};

bool hasHigherPriority(const std::string& aMaLop,
                       std::size_t aWaitlist,
                       const std::string& bMaLop,
                       std::size_t bWaitlist) {
    if (aWaitlist != bWaitlist) {
        return aWaitlist > bWaitlist;
    }
    return aMaLop < bMaLop;
}

class LinearBaseline {
public:
    explicit LinearBaseline(std::vector<ClassWaitlist> initial) : items_(std::move(initial)) {}

    std::string getMostOverloaded() const {
        if (items_.empty()) {
            return {};
        }
        std::size_t bestIdx = 0;
        for (std::size_t i = 1; i < items_.size(); ++i) {
            if (hasHigherPriority(items_[i].maLop,
                                  items_[i].waitlistSize,
                                  items_[bestIdx].maLop,
                                  items_[bestIdx].waitlistSize)) {
                bestIdx = i;
            }
        }
        return items_[bestIdx].maLop;
    }

    void upsertOrUpdate(const std::string& maLop, std::size_t waitlistSize) {
        if (maLop.empty()) {
            return;
        }
        for (std::size_t i = 0; i < items_.size(); ++i) {
            if (items_[i].maLop == maLop) {
                if (waitlistSize == 0) {
                    if (i + 1 != items_.size()) {
                        items_[i] = std::move(items_.back());
                    }
                    items_.pop_back();
                } else {
                    items_[i].waitlistSize = waitlistSize;
                }
                return;
            }
        }
        if (waitlistSize > 0) {
            items_.push_back(ClassWaitlist{maLop, waitlistSize});
        }
    }

    std::size_t size() const {
        return items_.size();
    }

private:
    std::vector<ClassWaitlist> items_;
};

std::vector<ClassWaitlist> generateDataset(std::size_t count, std::mt19937& rng) {
    std::uniform_int_distribution<std::size_t> initWaitlistDist(1, 500);

    std::vector<ClassWaitlist> classes;
    classes.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t courseIdx = i % 500;
        const std::string maMon = "IT" + std::to_string(courseIdx);
        const std::string maLop = maMon + ".L" + std::to_string(i);
        classes.push_back(ClassWaitlist{maLop, initWaitlistDist(rng)});
    }
    return classes;
}

std::vector<Operation> generateOperations(const std::vector<ClassWaitlist>& dataset,
                                          std::size_t opCount,
                                          std::mt19937& rng,
                                          std::size_t& outMaxOps,
                                          std::size_t& outUpdateOps,
                                          std::size_t& outRemoveZeroOps) {
    outMaxOps = 0;
    outUpdateOps = 0;
    outRemoveZeroOps = 0;
    if (dataset.empty()) {
        return {};
    }

    std::uniform_int_distribution<int> opRoll(0, 99);
    std::uniform_int_distribution<int> updateRoll(0, 99);
    std::uniform_int_distribution<std::size_t> pickIndex(0, dataset.size() - 1);
    std::uniform_int_distribution<std::size_t> normalWaitlistDist(1, 500);
    std::uniform_int_distribution<std::size_t> boostWaitlistDist(501, 1000);

    std::vector<Operation> ops;
    ops.reserve(opCount);
    for (std::size_t i = 0; i < opCount; ++i) {
        if (opRoll(rng) < 50) {
            ops.push_back(Operation{OpType::GetMax, {}, 0});
            ++outMaxOps;
        } else {
            const std::string& maLop = dataset[pickIndex(rng)].maLop;
            const int kind = updateRoll(rng);
            std::size_t newSize = 0;
            if (kind < 5) {
                newSize = 0;  // kiểm thử nhánh loại lớp hết chờ khỏi Heap
                ++outRemoveZeroOps;
            } else if (kind < 15) {
                newSize = boostWaitlistDist(rng);  // đẩy cao ưu tiên gần đỉnh
                ++outUpdateOps;
            } else {
                newSize = normalWaitlistDist(rng);  // cập nhật/thêm lại kèm đồng hạng
                ++outUpdateOps;
            }
            ops.push_back(Operation{OpType::Upsert, maLop, newSize});
        }
    }
    return ops;
}

bool runBenchmarkForScale(std::size_t classCount,
                          std::size_t opCount,
                          std::uint32_t seed,
                          std::vector<BenchmarkRow>& rows) {
    std::mt19937 rng(seed);
    const std::vector<ClassWaitlist> dataset = generateDataset(classCount, rng);

    std::size_t maxOps = 0;
    std::size_t updateOps = 0;
    std::size_t removeZeroOps = 0;
    const std::vector<Operation> ops =
        generateOperations(dataset, opCount, rng, maxOps, updateOps, removeZeroOps);

    // 1. Đo chi phí nạp N lớp vào MC2b bằng upsertOrUpdate (lúc chưa tích hợp Floyd Build-Heap)
    dsa::OverloadManager overload;
    const auto tBuildStart = Clock::now();
    for (const ClassWaitlist& item : dataset) {
        overload.upsertOrUpdate(item.maLop, item.waitlistSize);
    }
    const auto tBuildEnd = Clock::now();
    const double buildMs =
        std::chrono::duration<double, std::milli>(tBuildEnd - tBuildStart).count();

    // Baseline vector nạp trực tiếp dữ liệu duy nhất để tránh chi phí O(N^2) khi khởi tạo
    LinearBaseline linear(dataset);

    std::vector<std::string> linearTops;
    std::vector<std::string> heapTops;
    linearTops.reserve(maxOps);
    heapTops.reserve(maxOps);

    // 2. Đo Linear Scan trên chuỗi 10.000 thao tác xen kẽ
    const auto tLinearStart = Clock::now();
    for (const Operation& op : ops) {
        if (op.type == OpType::GetMax) {
            linearTops.push_back(linear.getMostOverloaded());
        } else {
            linear.upsertOrUpdate(op.maLop, op.waitlistSize);
        }
    }
    const auto tLinearEnd = Clock::now();
    const double linearMs =
        std::chrono::duration<double, std::milli>(tLinearEnd - tLinearStart).count();
    const double linearAvgNs =
        std::chrono::duration<double, std::nano>(tLinearEnd - tLinearStart).count() /
        static_cast<double>(opCount);

    // 3. Đo MC2b OverloadManager (IndexedMaxHeap) trên CÙNG chuỗi 10.000 thao tác
    const auto tHeapStart = Clock::now();
    for (const Operation& op : ops) {
        if (op.type == OpType::GetMax) {
            heapTops.push_back(overload.getMostOverloaded());
        } else {
            overload.upsertOrUpdate(op.maLop, op.waitlistSize);
        }
    }
    const auto tHeapEnd = Clock::now();
    const double heapMs =
        std::chrono::duration<double, std::milli>(tHeapEnd - tHeapStart).count();
    const double heapAvgNs =
        std::chrono::duration<double, std::nano>(tHeapEnd - tHeapStart).count() /
        static_cast<double>(opCount);

    // 4. Đối chiếu kết quả (không dùng assert vì bản Release -DNDEBUG sẽ bỏ qua assert)
    if (linearTops != heapTops) {
        std::cerr << "[ERROR] Ket qua max khong khop tai quy mo N = " << classCount << "\n";
        return false;
    }

    const std::size_t heapActiveCount = overload.getActiveWaitlistClasses(classCount + 1).size();
    if (heapActiveCount != linear.size()) {
        std::cerr << "[ERROR] So lop active khong khop tai quy mo N = " << classCount
                  << " (linear=" << linear.size() << ", mc2b=" << heapActiveCount << ")\n";
        return false;
    }

    const double speedup = heapMs > 0.0 ? (linearMs / heapMs) : 0.0;

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\n--- Quy mo N = " << classCount << " lop | " << opCount
              << " thao tac xen ke (seed=" << seed << ") ---\n";
    std::cout << "Phan bo thao tac:           max=" << maxOps << " | update=" << updateOps
              << " | remove(0)=" << removeZeroOps << "\n";
    std::cout << "Kiem chung ket qua:         OK (active cuoi=" << heapActiveCount
              << ", lastMax=" << (heapTops.empty() ? "(empty)" : heapTops.back()) << ")\n";
    std::cout << "Build MC2b (N upsert):      " << buildMs << " ms\n";
    std::cout << "Linear Scan tong / TB:      " << linearMs << " ms | " << linearAvgNs
              << " ns/thao tac\n";
    std::cout << "MC2b Heap tong / TB:        " << heapMs << " ms | " << heapAvgNs
              << " ns/thao tac\n";
    std::cout << "He so tang toc (speedup):   " << speedup << "x\n";
    rows.push_back(BenchmarkRow{
        classCount, opCount, seed, maxOps, updateOps, removeZeroOps,
        buildMs, linearMs, linearAvgNs, heapMs, heapAvgNs, speedup,
        heapActiveCount, heapTops.empty() ? std::string{} : heapTops.back()
    });
    return true;
}

bool writeCsvResults(const std::string& csvPath, const std::vector<BenchmarkRow>& rows) {
    std::ofstream csv(csvPath, std::ios::out | std::ios::trunc);
    if (!csv.is_open()) {
        return false;
    }

    csv << "N,ops,seed,max_ops,update_ops,remove_zero_ops,build_ms,"
           "linear_ms,linear_avg_ns,mc2b_ms,mc2b_avg_ns,speedup,active_count,last_max\n";
    csv << std::fixed << std::setprecision(3);
    for (const BenchmarkRow& row : rows) {
        csv << row.classCount << "," << row.opCount << "," << row.seed << ","
            << row.maxOps << "," << row.updateOps << "," << row.removeZeroOps << ","
            << row.buildMs << "," << row.linearMs << "," << row.linearAvgNs << ","
            << row.heapMs << "," << row.heapAvgNs << "," << row.speedup << ","
            << row.activeCount << "," << row.lastMax << "\n";
    }
    return csv.good();
}

}  // namespace

int main() {
    constexpr std::size_t kOpCount = 10000;
    constexpr std::uint32_t kSeed = 20261219;
    const std::string kCsvPath = "benchmark/mc2b_results.csv";
    std::vector<BenchmarkRow> rows;
    rows.reserve(2);

    std::cout << "=== Benchmark MC2b (OverloadManager IndexedMaxHeap) vs Linear Scan ===\n";
    if (!runBenchmarkForScale(10000, kOpCount, kSeed, rows)) {
        return 1;
    }
    if (!runBenchmarkForScale(100000, kOpCount, kSeed, rows)) {
        return 1;
    }
    if (!writeCsvResults(kCsvPath, rows)) {
        std::cerr << "[ERROR] Khong the ghi file CSV: " << kCsvPath << "\n";
        return 1;
    }
    std::cout << "\nDa xuat so lieu ra: " << kCsvPath << "\n";
    std::cout << "\n[DONE] MC2b benchmark hoan tat.\n";
    return 0;
}