#include "core/models/Types.h"
#include "core/modules/PrefixSearch.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

// Owner: Trần Thành Công (CON-06 — Benchmark YC3)

using dsa::ClassStatus;
using dsa::LopHocPhan;
using dsa::PrefixSearch;

namespace {

std::vector<LopHocPhan> generateClasses(std::size_t n, std::mt19937& rng) {
    static const std::vector<std::string> prefixes = {
        "CS", "IT", "SE", "MA", "PH", "EE", "ME", "CE", "BA", "EN",
        "AI", "DS", "IS", "NT", "CH", "BI", "EC", "LA", "AR", "SP"
    };

    std::uniform_int_distribution<int> prefDist(0, static_cast<int>(prefixes.size()) - 1);
    std::uniform_int_distribution<int> courseNumDist(100, 499);
    std::uniform_int_distribution<int> availDist(0, 99);

    std::vector<LopHocPhan> classes;
    classes.reserve(n);

    for (std::size_t i = 0; i < n; ++i) {
        LopHocPhan lop;
        std::string maMon = prefixes[prefDist(rng)] + std::to_string(courseNumDist(rng));
        lop.maMon = maMon;
        lop.maLop = maMon + "-" + std::to_string(100000 + i);
        lop.chiTieu = 50;

        int r = availDist(rng);
        if (r < 70) {
            lop.trangThai = ClassStatus::OPEN;
            lop.siSo = 20;  // 70% OPEN còn chỗ
        } else if (r < 90) {
            lop.trangThai = ClassStatus::OPEN;
            lop.siSo = 50;  // 20% OPEN đã đầy
        } else {
            lop.trangThai = ClassStatus::CLOSED;
            lop.siSo = 10;  // 10% CLOSED
        }
        classes.push_back(std::move(lop));
    }
    return classes;
}

std::vector<std::string> generateQueries(const std::vector<LopHocPhan>& classes,
                                         std::size_t queryCount,
                                         std::mt19937& rng) {
    std::uniform_int_distribution<std::size_t> idxDist(0, classes.size() - 1);
    std::uniform_int_distribution<int> kindDist(0, 9);

    std::vector<std::string> queries;
    queries.reserve(queryCount);

    for (std::size_t i = 0; i < queryCount; ++i) {
        int kind = kindDist(rng);
        if (kind < 2) {
            // 20% tiền tố không tồn tại
            queries.push_back("ZZ999");
        } else if (kind < 5) {
            // 30% tiền tố ngắn (2 ký tự)
            queries.push_back(classes[idxDist(rng)].maLop.substr(0, 2));
        } else if (kind < 8) {
            // 30% tiền tố trung bình (5 ký tự, ví dụ CS101)
            queries.push_back(classes[idxDist(rng)].maLop.substr(0, 5));
        } else {
            // 20% tiền tố dài (8 ký tự)
            const std::string& code = classes[idxDist(rng)].maLop;
            queries.push_back(code.substr(0, std::min<std::size_t>(8, code.size())));
        }
    }
    return queries;
}

std::vector<LopHocPhan*> linearSearchPrefix(const std::vector<LopHocPhan*>& allClasses,
                                            const std::string& prefix,
                                            std::size_t limit) {
    std::vector<LopHocPhan*> matches;
    for (LopHocPhan* lop : allClasses) {
        if (lop == nullptr) continue;
        if (lop->trangThai != ClassStatus::OPEN || lop->siSo >= lop->chiTieu) continue;
        if (lop->maLop.size() >= prefix.size() &&
            lop->maLop.compare(0, prefix.size(), prefix) == 0) {
            matches.push_back(lop);
        }
    }
    std::sort(matches.begin(), matches.end(), [](const LopHocPhan* a, const LopHocPhan* b) {
        return a->maLop < b->maLop;
    });
    if (matches.size() > limit) {
        matches.resize(limit);
    }
    return matches;
}

struct BenchResult {
    std::size_t n = 0;
    std::size_t ops = 0;
    std::size_t limitK = 0;
    double trieBuildMs = 0.0;
    double trieQueryMs = 0.0;
    double linearQueryMs = 0.0;
    std::size_t totalHits = 0;
};

BenchResult runCase(std::size_t n, std::size_t queryCount, std::size_t limitK, unsigned seed) {
    std::mt19937 rng(seed);
    std::vector<LopHocPhan> classes = generateClasses(n, rng);
    std::vector<LopHocPhan*> ptrs;
    ptrs.reserve(n);
    for (auto& lop : classes) {
        ptrs.push_back(&lop);
    }
    std::vector<std::string> queries = generateQueries(classes, queryCount, rng);

    // 1. Đo thời gian dựng Trie (không tính vào thời gian truy vấn)
    PrefixSearch prefixSearch;
    auto tBuildStart = std::chrono::steady_clock::now();
    for (LopHocPhan* p : ptrs) {
        prefixSearch.insert(p);
    }
    auto tBuildEnd = std::chrono::steady_clock::now();

    // 2. Đo thời gian chuỗi 10.000 truy vấn trên Trie
    std::size_t trieHits = 0;
    auto tTrieStart = std::chrono::steady_clock::now();
    for (const std::string& q : queries) {
        auto res = prefixSearch.searchPrefix(q, limitK);
        trieHits += res.size();
    }
    auto tTrieEnd = std::chrono::steady_clock::now();

    // 3. Đo thời gian chuỗi 10.000 truy vấn bằng quét tuyến tính + sort
    std::size_t linearHits = 0;
    auto tLinearStart = std::chrono::steady_clock::now();
    for (const std::string& q : queries) {
        auto res = linearSearchPrefix(ptrs, q, limitK);
        linearHits += res.size();
    }
    auto tLinearEnd = std::chrono::steady_clock::now();

    // Kiểm chứng 2 cách trả về cùng tổng số kết quả
    if (trieHits != linearHits) {
        std::cerr << "[CANH BAO] Lech so ket qua: Trie=" << trieHits
                  << " vs Linear=" << linearHits << "\n";
    }

    BenchResult out;
    out.n = n;
    out.ops = queryCount;
    out.limitK = limitK;
    out.trieBuildMs = std::chrono::duration<double, std::milli>(tBuildEnd - tBuildStart).count();
    out.trieQueryMs = std::chrono::duration<double, std::milli>(tTrieEnd - tTrieStart).count();
    out.linearQueryMs = std::chrono::duration<double, std::milli>(tLinearEnd - tLinearStart).count();
    out.totalHits = trieHits;
    return out;
}

}  // namespace

int main() {
    const std::size_t queryCount = 10000;
    const std::size_t limitK = 10;
    const unsigned seed = 42;
    const std::vector<std::size_t> sizes = {10000, 100000};

    std::vector<BenchResult> results;
    for (std::size_t n : sizes) {
        std::cout << "Dang do N = " << n << " (" << queryCount << " truy van, K = " << limitK
                  << ")...\n";
        results.push_back(runCase(n, queryCount, limitK, seed));
    }

    std::cout << "\n=== KET QUA BENCHMARK YC3 (Trie vs Quet tuyen tinh) ===\n";
    std::cout << std::fixed << std::setprecision(3);
    for (const auto& r : results) {
        double speedup = r.trieQueryMs > 0.0 ? (r.linearQueryMs / r.trieQueryMs) : 0.0;
        std::cout << "N = " << r.n
                  << " | Build Trie: " << r.trieBuildMs << " ms"
                  << " | Trie Query: " << r.trieQueryMs << " ms"
                  << " | Linear Query: " << r.linearQueryMs << " ms"
                  << " | Speedup: " << speedup << "x"
                  << " | Hits: " << r.totalHits << "\n";
    }

    // Xuất CSV ngoài vùng đo để tổng hợp biểu đồ
    std::ofstream csv("benchmark/yc3_results.csv");
    if (csv.is_open()) {
        csv << "N,ops,K,trie_build_ms,trie_query_ms,linear_query_ms,total_hits\n";
        csv << std::fixed << std::setprecision(3);
        for (const auto& r : results) {
            csv << r.n << "," << r.ops << "," << r.limitK << ","
                << r.trieBuildMs << "," << r.trieQueryMs << ","
                << r.linearQueryMs << "," << r.totalHits << "\n";
        }
        std::cout << "\nDa xuat so lieu ra: benchmark/yc3_results.csv\n";
    }
    return 0;
}