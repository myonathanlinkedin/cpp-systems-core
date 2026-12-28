#pragma once

#include <vector>
#include <cstddef>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <random>
#include <cassert>

namespace approx {

// Simple dense matrix stored in row‑major order.
struct Matrix {
    std::size_t rows = 0;
    std::size_t cols = 0;
    std::vector<double> data; // size = rows * cols

    // Default constructor required for containers.
    Matrix() = default;
    Matrix(std::size_t r, std::size_t c, double fill = 0.0)
        : rows(r), cols(c), data(r * c, fill) {};

    // Access element (i,j) with bounds checking in debug builds.
    double& operator()(std::size_t i, std::size_t j) {
        assert(i < rows && j < cols);
        return data[i * cols + j];
    }
    const double& operator()(std::size_t i, std::size_t j) const {
        assert(i < rows && j < cols);
        return data[i * cols + j];
    }

    // Fill matrix with zeros.
    void zero() { std::fill(data.begin(), data.end(), 0.0); }
};

// Compute the Frobenius norm of a matrix.
inline double frobeniusNorm(const Matrix& M) {
    double sum = std::inner_product(M.data.begin(), M.data.end(),
                                    M.data.begin(), 0.0);
    return std::sqrt(sum);
}

// Compute the difference of two matrices (A - B). Dimensions must match.
inline Matrix subtract(const Matrix& A, const Matrix& B) {
    assert(A.rows == B.rows && A.cols == B.cols);
    Matrix R(A.rows, A.cols);
    for (std::size_t i = 0; i < A.data.size(); ++i) {
        R.data[i] = A.data[i] - B.data[i];
    }
    return R;
}

} // namespace approx
