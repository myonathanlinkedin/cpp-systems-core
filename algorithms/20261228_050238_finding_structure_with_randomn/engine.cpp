#include <vector>
#include <cassert>
#include <algorithm>
#include <random>
#include <cmath>

#include "types.hpp"

namespace approx {

// Generate a matrix with i.i.d. standard normal entries.
inline Matrix randomGaussianMatrix(std::size_t rows, std::size_t cols) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<double> dist(0.0, 1.0);
    Matrix G(rows, cols);
    for (auto& v : G.data) {
        v = dist(gen);
    }
    return G;
}

// Matrix multiplication: C = A * B. Requires A.cols == B.rows.
inline Matrix multiply(const Matrix& A, const Matrix& B) {
    assert(A.cols == B.rows);
    Matrix C(A.rows, B.cols, 0.0);
    for (std::size_t i = 0; i < A.rows; ++i) {
        for (std::size_t k = 0; k < A.cols; ++k) {
            double aik = A(i, k);
            for (std::size_t j = 0; j < B.cols; ++j) {
                C(i, j) += aik * B(k, j);
            }
        }
    }
    return C;
}

// Transpose of a matrix.
inline Matrix transpose(const Matrix& A) {
    Matrix At(A.cols, A.rows);
    for (std::size_t i = 0; i < A.rows; ++i) {
        for (std::size_t j = 0; j < A.cols; ++j) {
            At(j, i) = A(i, j);
        }
    }
    return At;
}

// Classical Gram–Schmidt orthogonalization.
// Input: Y (m x l) with l <= m.
// Output: Q (m x l) with orthonormal columns.
inline Matrix gramSchmidt(const Matrix& Y) {
    std::size_t m = Y.rows;
    std::size_t l = Y.cols;
    Matrix Q(m, l, 0.0);
    for (std::size_t i = 0; i < l; ++i) {
        // Copy i‑th column of Y into q.
        std::vector<double> q(m);
        for (std::size_t r = 0; r < m; ++r) {
            q[r] = Y(r, i);
        }
        // Subtract projections onto previous q's.
        for (std::size_t j = 0; j < i; ++j) {
            double dot = 0.0;
            for (std::size_t r = 0; r < m; ++r) {
                dot += q[r] * Q(r, j);
            }
            for (std::size_t r = 0; r < m; ++r) {
                q[r] -= dot * Q(r, j);
            }
        }
        // Normalize.
        double norm = std::sqrt(std::inner_product(q.begin(), q.end(),
                                                   q.begin(), 0.0));
        assert(norm > 0.0 && "Matrix Y has linearly dependent columns");
        for (std::size_t r = 0; r < m; ++r) {
            Q(r, i) = q[r] / norm;
        }
    }
    return Q;
}

// Approximate matrix A with a rank‑k matrix using a random projection.
// Returns \tilde{A} = Q * (Q^T * A), where Q spans the range of AΩ.
inline Matrix approximateMatrix(const Matrix& A,
                                std::size_t rank,
                                std::size_t oversample = 5) {
    // Clamp rank to feasible range.
    std::size_t maxRank = std::min(A.rows, A.cols);
    if (rank > maxRank) rank = maxRank;
    if (rank == 0) return Matrix(A.rows, A.cols, 0.0);

    std::size_t l = rank + oversample; // target dimension of random subspace
    if (l > A.cols) l = A.cols; // cannot exceed column dimension

    // Step 1: draw a Gaussian test matrix Ω (n x l).
    Matrix Omega = randomGaussianMatrix(A.cols, l);

    // Step 2: form Y = A * Ω (m x l).
    Matrix Y = multiply(A, Omega);

    // Step 3: compute an orthonormal basis Q for the range of Y.
    Matrix Q = gramSchmidt(Y); // (m x l)

    // Step 4: project A onto the subspace spanned by Q.
    Matrix Qt = transpose(Q);          // (l x m)
    Matrix B = multiply(Qt, A);        // (l x n)
    Matrix approx = multiply(Q, B);    // (m x n)

    return approx;
}

} // namespace approx
