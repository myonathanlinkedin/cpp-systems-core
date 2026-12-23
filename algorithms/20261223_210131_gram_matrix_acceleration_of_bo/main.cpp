#include <iostream>
#include <vector>
#include <cassert>
#include <cmath>
#include "types.hpp"
#include "core.hpp"

namespace test {

constexpr double EPS = 1e-6;

// Helper to compare two vectors within tolerance
bool approx_equal(const std::vector<double>& a, const std::vector<double>& b, double eps = EPS) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::abs(a[i] - b[i]) > eps) return false;
    }
    return true;
}

// Test 1: Identity matrix should recover target directly
void test_identity() {
    std::vector<std::vector<double>> X = {
        {1.0, 0.0, 0.0},
        {0.0, 1.0, 0.0},
        {0.0, 0.0, 1.0}
    };
    std::vector<double> y = {1.5, -2.0, 3.3};

    BoostResult res = boost_temporal_response(X, y, 20, 1.0);
    assert(approx_equal(res.coefficients, y));
}

// Test 2: Known linear combination
void test_linear_combination() {
    // X with 2 features, 4 samples
    std::vector<std::vector<double>> X = {
        {1.0, 2.0},
        {2.0, 1.0},
        {3.0, 0.0},
        {0.0, 3.0}
    };
    // True coefficients
    std::vector<double> true_beta = {0.7, -0.4};
    // y = X * beta
    std::vector<double> y(4, 0.0);
    for (std::size_t i = 0; i < X.size(); ++i) {
        y[i] = X[i][0] * true_beta[0] + X[i][1] * true_beta[1];
    }

    BoostResult res = boost_temporal_response(X, y, 100, 0.5);
    assert(approx_equal(res.coefficients, true_beta, 1e-3));
}

// Test 3: Zero iterations returns zero vector
void test_zero_iterations() {
    std::vector<std::vector<double>> X = {
        {1.0, 2.0},
        {3.0, 4.0}
    };
    std::vector<double> y = {5.0, 6.0};

    BoostResult res = boost_temporal_response(X, y, 0, 1.0);
    std::vector<double> zero(2, 0.0);
    assert(approx_equal(res.coefficients, zero));
}

// Test 4: Gram matrix correctness on small matrix
void test_gram_matrix() {
    std::vector<std::vector<double>> X = {
        {1.0, 2.0},
        {3.0, 4.0},
        {5.0, 6.0}
    };
    // Expected G = X^T X
    // G[0][0] = 1^2+3^2+5^2 = 35
    // G[0][1] = G[1][0] = 1*2+3*4+5*6 = 44
    // G[1][1] = 2^2+4^2+6^2 = 56
    std::vector<std::vector<double>> G = compute_gram(X);
    assert(std::abs(G[0][0] - 35.0) < EPS);
    assert(std::abs(G[0][1] - 44.0) < EPS);
    assert(std::abs(G[1][0] - 44.0) < EPS);
    assert(std::abs(G[1][1] - 56.0) < EPS);
}

// Run all tests
void run_all() {
    test_identity();
    test_linear_combination();
    test_zero_iterations();
    test_gram_matrix();
    std::cout << "All unit tests passed.\n";
}

} // namespace test

int main() {
    test::run_all();
    return 0;
}
