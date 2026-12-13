#include <stdexcept>

#pragma once

#include <vector>
#include <functional>
#include <string>
#include "types.hpp"

namespace lirk {

// Compute dot product of two equal‑length float vectors.
// Result is stored in `out`. Throws std::invalid_argument on size mismatch.
void dot_product(const std::vector<float>& a,
                 const std::vector<float>& b,
                 float& out);

// Multiply two square matrices (row‑major, size N×N) producing C = A·B.
// All matrices must have size N*N. Throws std::invalid_argument on mismatch.
void matrix_mul(const std::vector<float>& A,
                const std::vector<float>& B,
                std::vector<float>& C,
                std::size_t N);

// Run a generic kernel `func` and return a BenchmarkResult.
// `ops` is the number of floating‑point operations the kernel performed.
BenchmarkResult run_kernel(const std::string& name,
                           const std::function<void()>& func,
                           std::size_t ops);

} // namespace lirk
