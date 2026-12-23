#include <vector>

#include "core.hpp"
#include <cassert>
#include <algorithm>
#include <cmath>
#include <numeric>

namespace detail {

// Helper to extract column j from matrix X (row-major)
inline std::vector<double> get_column(const std::vector<std::vector<double>>& X, std::size_t j) {
    std::vector<double> col;
    col.reserve(X.size());
    for (const auto& row : X) {
        assert(j < row.size());
        col.push_back(row[j]);
    }
    return col;
}

// Dot product of two vectors
inline double dot(const std::vector<double>& a, const std::vector<double>& b) {
    assert(a.size() == b.size());
    double sum = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        sum += a[i] * b[i];
    }
    return sum;
}

// Scale vector by scalar and add to target: target += alpha * src
inline void axpy(double alpha, const std::vector<double>& src, std::vector<double>& target) {
    assert(src.size() == target.size());
    for (std::size_t i = 0; i < src.size(); ++i) {
        target[i] += alpha * src[i];
    }
}

} // namespace detail

std::vector<std::vector<double>> compute_gram(const std::vector<std::vector<double>>& X) {
    // X: n x p (row-major)
    assert(!X.empty());
    std::size_t n = X.size();
    std::size_t p = X[0].size();
    // Verify rectangular shape
    for (const auto& row : X) {
        assert(row.size() == p);
    }

    std::vector<std::vector<double>> G(p, std::vector<double>(p, 0.0));
    // Compute G = X^T * X
    for (std::size_t i = 0; i < n; ++i) {
        const auto& row = X[i];
        for (std::size_t j = 0; j < p; ++j) {
            double xij = row[j];
            for (std::size_t k = 0; k <= j; ++k) {
                G[j][k] += xij * row[k];
            }
        }
    }
    // Fill upper triangle
    for (std::size_t j = 0; j < p; ++j) {
        for (std::size_t k = 0; k < j; ++k) {
            G[k][j] = G[j][k];
        }
    }
    return G;
}

BoostResult boost_temporal_response(const std::vector<std::vector<double>>& X,
                                    const std::vector<double>& y,
                                    int n_iters,
                                    double learning_rate) {
    assert(!X.empty());
    std::size_t n = X.size();
    std::size_t p = X[0].size();
    assert(y.size() == n);
    assert(n_iters >= 0);
    assert(learning_rate >= 0.0);

    // Pre‑compute columns for fast access
    std::vector<std::vector<double>> columns(p);
    for (std::size_t j = 0; j < p; ++j) {
        columns[j] = detail::get_column(X, j);
    }

    // Pre‑compute Gram matrix diagonal (X_j^T X_j) for step size denominator
    std::vector<double> gram_diag(p, 0.0);
    for (std::size_t j = 0; j < p; ++j) {
        gram_diag[j] = detail::dot(columns[j], columns[j]);
        // Guard against zero‑norm columns
        if (gram_diag[j] == 0.0) gram_diag[j] = 1e-12;
    }

    std::vector<double> coeffs(p, 0.0);
    std::vector<double> residual = y; // r = y - X * coeffs, initially y

    for (int iter = 0; iter < n_iters; ++iter) {
        // Compute correlations c_j = X_j^T r
        std::vector<double> corr(p, 0.0);
        for (std::size_t j = 0; j < p; ++j) {
            corr[j] = detail::dot(columns[j], residual);
        }

        // Select coordinate with maximal absolute correlation
        std::size_t best_j = 0;
        double best_val = std::abs(corr[0]);
        for (std::size_t j = 1; j < p; ++j) {
            double val = std::abs(corr[j]);
            if (val > best_val) {
                best_val = val;
                best_j = j;
            }
        }

        // If correlation is effectively zero, break early
        if (best_val < 1e-12) break;

        // Compute update delta = learning_rate * c_j / (X_j^T X_j)
        double delta = learning_rate * corr[best_j] / gram_diag[best_j];
        coeffs[best_j] += delta;

        // Update residual: r = r - delta * X_{best_j}
        detail::axpy(-delta, columns[best_j], residual);
    }

    return BoostResult{coeffs};
}
