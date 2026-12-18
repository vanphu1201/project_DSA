#include "core/coordinator/RegistrationSystem.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>

// Owner: Trần Thành Công (CON-06 — Harness tổng hợp; giữ nguyên bài đo riêng của từng chủ module)

int main() {
    using Clock = std::chrono::steady_clock;

    dsa::RegistrationSystem system;
    (void)system;

    const auto start = Clock::now();
    volatile std::uint64_t sink = 0;
    for (int i = 0; i < 10000; ++i) {
        sink += static_cast<std::uint64_t>(i);
    }
    const auto end = Clock::now();

    const auto elapsedNs =
        std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();

    std::cout << "[Benchmark Harness M0] steady_clock san sang (baseline 10k loop: "
              << elapsedNs << " ns)\n";
    return 0;
}
