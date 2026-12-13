#include <iostream>
#include <vector>
#include <cassert>
#include <cmath>
#include "types.hpp"
#include "core.hpp"

using namespace lirk;

// Helper to compare floating point values within tolerance.
static bool approx_equal(float a, float b, float eps = 1e-5f) {
    return std::fabs(a - b) <= eps;
}

// Unit test for dot_product.
static void test_dot_product() {
    std::vector<float> a = {1.0f, 2.0f, 3.0f};
    std::vector<float> b = {4.0f, -5.0f, 6.0f};
    float result = 0.0f;
    dot_product(a, b, result);
    // Expected: 1*4 + 2*(-5) + 3*6 = 4 -10 +18 = 12
    assert(approx_equal(result, 12.0f));
}

// Unit test for matrix_mul (2×2 identity * arbitrary).
static void test_matrix_mul() {
    std::size_t N = 2;
    std::vector<float> I = {1.0f, 0.0f,
                            0.0f, 1.0f};
    std::vector<float> M = {5.0f, 7.0f,
                            2.0f, 3.0f};
    std::vector<float> C;
    matrix_mul(I, M, C, N);
    // C should equal M.
    for (std::size_t i = 0; i < N * N; ++i) {
        assert(approx_equal(C[i], M[i]));
    }
}

// Simple benchmark kernel: repeated dot product on large vectors.
static void benchmark_dot_product() {
    const std::size_t len = 1 << 20; // ~1M elements
    std::vector<float> a(len, 1.0f);
    std::vector<float> b(len, 2.0f);
    float result = 0.0f;
    // Number of floating‑point multiplications+adds per dot = 2*len
    std::size_t ops = 2 * len;
    auto bench = run_kernel("dot_product_large",
                            [&]() { dot_product(a, b, result); },
                            ops);
    std::cout << bench.name << ": " << bench.duration_ms << " ms, "
              << bench.gflops << " GFLOPS\n";
    // Verify result correctness (should be 2*len)
    assert(approx_equal(result, static_cast<float>(2 * len)));
}

// Simple benchmark kernel: matrix multiplication of size 256.
static void benchmark_matrix_mul() {
    const std::size_t N = 256;
    std::vector<float> A(N * N);
    std::vector<float> B(N * N);
    // Fill with deterministic values.
    for (std::size_t i = 0; i < N * N; ++i) {
        A[i] = static_cast<float>(i % 13 + 1);
        B[i] = static_cast<float>((i * 7) % 17 + 1);
    }
    std::vector<float> C;
    // Each multiplication does N^3 multiply‑add pairs => 2*N^3 FLOPs.
    std::size_t ops = 2 * N * N * N;
    auto bench = run_kernel("matrix_mul_256",
                            [&]() { matrix_mul(A, B, C, N); },
                            ops);
    std::cout << bench.name << ": " << bench.duration_ms << " ms, "
              << bench.gflops << " GFLOPS\n";
    // Spot‑check a few entries against a naïve reference.
    // Compute C[0] = sum_k A[0,k] * B[k,0]
    float expected = 0.0f;
    for (std::size_t k = 0; k < N; ++k) {
        expected += A[0 * N + k] * B[k * N + 0];
    }
    assert(approx_equal(C[0], expected));
}

// Entry point runs all unit tests and a brief benchmark.
int main() {
    std::cout << "Running LIRK‑Bench unit tests...\n";
    test_dot_product();
    test_matrix_mul();
    std::cout << "All correctness tests passed.\n\n";

    std::cout << "Running lightweight benchmarks (may vary per hardware)...\n";
    benchmark_dot_product();
    benchmark_matrix_mul();

    std::cout << "\nLIRK‑Bench completed.\n";
    return 0;
}
