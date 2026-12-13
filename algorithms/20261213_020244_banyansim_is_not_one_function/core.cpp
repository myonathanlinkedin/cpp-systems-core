#include <vector>
#include <string>
#include <functional>

#include "core.hpp"

#include <stdexcept>
#include <chrono>
#include <algorithm>
#include <numeric>

namespace lirk {

void dot_product(const std::vector<float>& a,
                 const std::vector<float>& b,
                 float& out) {
    if (a.size() != b.size()) {
        throw std::invalid_argument("dot_product: vector size mismatch");
    }
    // Use std::inner_product for clarity and potential SIMD.
    out = std::inner_product(a.begin(), a.end(), b.begin(), 0.0f);
}

void matrix_mul(const std::vector<float>& A,
                const std::vector<float>& B,
                std::vector<float>& C,
                std::size_t N) {
    if (A.size() != N * N || B.size() != N * N) {
        throw std::invalid_argument("matrix_mul: input matrix size mismatch");
    }
    C.assign(N * N, 0.0f);
    // Classic triple loop; compiler may auto‑vectorize.
    for (std::size_t i = 0; i < N; ++i) {
        for (std::size_t k = 0; k < N; ++k) {
            float aik = A[i * N + k];
            for (std::size_t j = 0; j < N; ++j) {
                C[i * N + j] += aik * B[k * N + j];
            }
        }
    }
}

BenchmarkResult run_kernel(const std::string& name,
                           const std::function<void()>& func,
                           std::size_t ops) {
    using clock = std::chrono::high_resolution_clock;
    auto start = clock::now();
    func(); // Execute the kernel.
    auto end = clock::now();
    std::chrono::duration<double, std::milli> elapsed = end - start;
    return BenchmarkResult(name, elapsed.count(), ops);
}

} // namespace lirk
