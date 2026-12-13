#pragma once

#include <string>

namespace lirk {

struct BenchmarkResult {
    std::string name;
    double duration_ms = 0.0;   // elapsed time in milliseconds
    std::size_t operations = 0; // number of primitive operations performed
    double gflops = 0.0;        // billions of floating‑point operations per second

    BenchmarkResult() = default;
    BenchmarkResult(const std::string& n, double d, std::size_t ops)
        : name(n), duration_ms(d), operations(ops) {
        if (duration_ms > 0.0) {
            gflops = (static_cast<double>(operations) / 1e9) / (duration_ms / 1e3);
        };
    }
};

} // namespace lirk
