#include <iostream>
#include <vector>
#include <cassert>
#include "core.cpp"

void test_small_matrix() {
    // 3x3 matrix:
    // [10 0 0]
    // [0 20 0]
    // [0 0 30]
    SparseMatrixCSR mat(3, 3,
        {0, 1, 2, 3},
        {0, 1, 2},
        {10.0, 20.0, 30.0});
    std::vector<double> x = {1.0, 2.0, 3.0};
    std::vector<double> y;
    spmv(mat, x, y);
    assert(y[0] == 10.0);
    assert(y[1] == 40.0);
    assert(y[2] == 90.0);
}

void test_parallel_consistency() {
    // 4x4 matrix with some sparsity
    SparseMatrixCSR mat(4, 4,
        {0, 2, 4, 5, 7},
        {0, 3, 1, 2, 0, 2, 3},
        {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0});
    std::vector<double> x = {1, 2, 3, 4};
    std::vector<double> y_seq, y_par;
    spmv(mat, x, y_seq);
    spmv_parallel(mat, x, y_par, 2);
    assert(y_seq == y_par);
}

int main() {
    test_small_matrix();
    test_parallel_consistency();
    std::cout << "All tests passed.\n";
    return 0;
}
