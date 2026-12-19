#include "types.hpp"
#include "core.hpp"
#include <iostream>
#include <random>
#include <cassert>
#include <cmath>

int main() {
    std::mt19937 rng(42);
    // Test 1: Small deterministic matrix
    Matrix A1 = {{1, 2, 3},
                 {4, 5, 6},
                 {7, 8, 9}};
    Matrix A1_hat = random_projection_approximation(A1, 2, rng);
    double err1 = frobenius_norm(subtract(A1, A1_hat));
    double norm1 = frobenius_norm(A1);
    assert(err1 <= 1e-6 * norm1);
    // Test 2: Random matrix 10x10, rank 5
    Matrix A2 = random_matrix(10, 10, rng);
    Matrix A2_hat = random_projection_approximation(A2, 5, rng);
    double err2 = frobenius_norm(subtract(A2, A2_hat));
    double norm2 = frobenius_norm(A2);
    assert(err2 <= 0.1 * norm2);
    // Test 3: k = 0
    Matrix A3 = random_matrix(5, 5, rng);
    Matrix A3_hat = random_projection_approximation(A3, 0, rng);
    double err3 = frobenius_norm(subtract(A3, A3_hat));
    double norm3 = frobenius_norm(A3);
    assert(std::abs(err3 - norm3) < 1e-12);
    // Test 4: k > min(m,n)
    Matrix A4 = random_matrix(4, 6, rng);
    Matrix A4_hat = random_projection_approximation(A4, 10, rng); // k > min
    assert(A4_hat.size() == A4.size() && A4_hat[0].size() == A4[0].size());
    // Test 5: Orthogonality of Q
    Matrix Omega = random_matrix(6, 3, rng);
    Matrix Y = multiply(A4, Omega);
    Matrix Q = orthonormal_basis(Y);
    Matrix QtQ = multiply(transpose(Q), Q);
    for (std::size_t i = 0; i < QtQ.size(); ++i)
        for (std::size_t j = 0; j < QtQ[0].size(); ++j)
            if (i == j)
                assert(std::abs(QtQ[i][j] - 1.0) < 1e-6);
            else
                assert(std::abs(QtQ[i][j]) < 1e-6);
    std::cout << "All tests passed.\n";
    return 0;
}
