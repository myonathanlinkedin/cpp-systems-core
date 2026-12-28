#include <iostream>
#include <cassert>

#include "types.hpp"
#include "engine.cpp"

int main() {
    using namespace approx;

    // Helper to create a low‑rank matrix A = U * V.
    auto createLowRank = [](std::size_t m, std::size_t n,
                            std::size_t r) -> Matrix {
        Matrix U = randomGaussianMatrix(m, r);
        Matrix V = randomGaussianMatrix(r, n);
        return multiply(U, V);
    };

    // Test 1: exact recovery for a rank‑r matrix.
    {
        const std::size_t m = 30, n = 25, r = 3;
        Matrix A = createLowRank(m, n, r);
        Matrix A_approx = approximateMatrix(A, r);
        double err = frobeniusNorm(subtract(A, A_approx));
        // Since A has exact rank r, the projection should be exact up to
        // floating‑point noise.
        assert(err < 1e-6 && "Exact low‑rank recovery failed");
    }

    // Test 2: overshooting the rank (r+2) should not increase error.
    {
        const std::size_t m = 40, n = 35, r = 4;
        Matrix A = createLowRank(m, n, r);
        Matrix A_approx_r = approximateMatrix(A, r);
        Matrix A_approx_r2 = approximateMatrix(A, r + 2);
        double err_r = frobeniusNorm(subtract(A, A_approx_r));
        double err_r2 = frobeniusNorm(subtract(A, A_approx_r2));
        assert(err_r2 <= err_r + 1e-8 && "Higher rank increased error");
    }

    // Test 3: edge case rank = 0 yields zero matrix.
    {
        const std::size_t m = 10, n = 8;
        Matrix A = randomGaussianMatrix(m, n);
        Matrix Z = approximateMatrix(A, 0);
        double err = frobeniusNorm(Z);
        assert(err < 1e-12 && "Zero‑rank approximation not zero");
    }

    // Test 4: rank larger than possible dimensions is clamped.
    {
        const std::size_t m = 12, n = 9, r = 20; // r > min(m,n)
        Matrix A = randomGaussianMatrix(m, n);
        Matrix A_approx = approximateMatrix(A, r);
        // Result should be exactly A (full rank reconstruction).
        double err = frobeniusNorm(subtract(A, A_approx));
        assert(err < 1e-6 && "Clamping of excessive rank failed");
    }

    // Demo output (optional, not part of assertions).
    {
        const std::size_t m = 6, n = 5, r = 2;
        Matrix A = createLowRank(m, n, r);
        Matrix A_approx = approximateMatrix(A, r);
        std::cout << "Original matrix (first row): ";
        for (std::size_t j = 0; j < n; ++j) std::cout << A(0, j) << ' ';
        std::cout << "\nApproximation (first row): ";
        for (std::size_t j = 0; j < n; ++j) std::cout << A_approx(0, j) << ' ';
        std::cout << "\n";
    }

    std::cout << "All tests passed.\n";
    return 0;
}
