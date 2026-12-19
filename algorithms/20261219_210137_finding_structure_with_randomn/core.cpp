#include <vector>
#include <random>

#include "core.hpp"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <stdexcept>

Matrix random_matrix(std::size_t rows, std::size_t cols, std::mt19937& rng) {
    std::normal_distribution<double> dist(0.0, 1.0);
    Matrix M(rows, std::vector<double>(cols));
    for (auto& row : M)
        for (auto& val : row)
            val = dist(rng);
    return M;
}

Matrix transpose(const Matrix& M) {
    if (M.empty()) return Matrix{};
    std::size_t rows = M.size(), cols = M[0].size();
    Matrix T(cols, std::vector<double>(rows));
    for (std::size_t i = 0; i < rows; ++i)
        for (std::size_t j = 0; j < cols; ++j)
            T[j][i] = M[i][j];
    return T;
}

Matrix multiply(const Matrix& A, const Matrix& B) {
    if (A.empty() || B.empty() || A[0].size() != B.size())
        throw std::invalid_argument("Matrix dimensions mismatch for multiplication");
    std::size_t m = A.size(), n = B[0].size(), p = A[0].size();
    Matrix C(m, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < m; ++i)
        for (std::size_t k = 0; k < p; ++k)
            for (std::size_t j = 0; j < n; ++j)
                C[i][j] += A[i][k] * B[k][j];
    return C;
}

Matrix subtract(const Matrix& A, const Matrix& B) {
    if (A.size() != B.size() || (A.empty() ? 0 : A[0].size()) != (B.empty() ? 0 : B[0].size()))
        throw std::invalid_argument("Matrix dimensions mismatch for subtraction");
    std::size_t rows = A.size(), cols = A.empty() ? 0 : A[0].size();
    Matrix R(rows, std::vector<double>(cols));
    for (std::size_t i = 0; i < rows; ++i)
        for (std::size_t j = 0; j < cols; ++j)
            R[i][j] = A[i][j] - B[i][j];
    return R;
}

double frobenius_norm(const Matrix& M) {
    double sum = 0.0;
    for (const auto& row : M)
        for (double v : row)
            sum += v * v;
    return std::sqrt(sum);
}

Matrix orthonormal_basis(const Matrix& Y) {
    if (Y.empty()) return Matrix{};
    std::size_t m = Y.size(), n = Y[0].size();
    Matrix Q(m, std::vector<double>(n, 0.0));
    for (std::size_t j = 0; j < n; ++j) {
        // Copy column j of Y
        std::vector<double> v(m);
        for (std::size_t i = 0; i < m; ++i) v[i] = Y[i][j];
        // Subtract projections onto previous Q columns
        for (std::size_t i = 0; i < j; ++i) {
            double dot = 0.0;
            for (std::size_t k = 0; k < m; ++k) dot += Q[k][i] * v[k];
            for (std::size_t k = 0; k < m; ++k) v[k] -= dot * Q[k][i];
        }
        // Normalize
        double norm = std::sqrt(std::inner_product(v.begin(), v.end(), v.begin(), 0.0));
        if (norm < 1e-12) continue; // Skip near-zero column
        for (std::size_t k = 0; k < m; ++k) Q[k][j] = v[k] / norm;
    }
    return Q;
}

Matrix random_projection_approximation(const Matrix& A, std::size_t k, std::mt19937& rng) {
    if (A.empty()) return Matrix{};
    std::size_t m = A.size(), n = A[0].size();
    k = std::min(k, std::min(m, n));
    // Step 1: Random Gaussian matrix Omega (n x k)
    Matrix Omega = random_matrix(n, k, rng);
    // Step 2: Sample Y = A * Omega (m x k)
    Matrix Y = multiply(A, Omega);
    // Step 3: Orthonormal basis Q of Y (m x k)
    Matrix Q = orthonormal_basis(Y);
    // Step 4: Project A onto Q: B = Q^T * A (k x n)
    Matrix Qt = transpose(Q);
    Matrix B = multiply(Qt, A);
    // Step 5: Approximation: A_hat = Q * B (m x n)
    Matrix A_hat = multiply(Q, B);
    return A_hat;
}
