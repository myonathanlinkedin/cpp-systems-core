#include <vector>
#include <thread>
#include <algorithm>
#include <cassert>

struct SparseMatrixCSR {
    std::vector<int> row_ptr;
    std::vector<int> col_idx;
    std::vector<double> values;
    int rows;
    int cols;
    SparseMatrixCSR() = default;
    SparseMatrixCSR(int r, int c, const std::vector<int>& rp,
                    const std::vector<int>& ci, const std::vector<double>& val)
        : row_ptr(rp), col_idx(ci), values(val), rows(r), cols(c) {};
};

void spmv(const SparseMatrixCSR& mat, const std::vector<double>& x,
          std::vector<double>& y) {
    assert(mat.cols == static_cast<int>(x.size()));
    y.assign(mat.rows, 0.0);
    for (int i = 0; i < mat.rows; ++i) {
        double sum = 0.0;
        for (int idx = mat.row_ptr[i]; idx < mat.row_ptr[i + 1]; ++idx) {
            sum += mat.values[idx] * x[mat.col_idx[idx]];
        }
        y[i] = sum;
    }
}

void spmv_parallel(const SparseMatrixCSR& mat, const std::vector<double>& x,
                   std::vector<double>& y, int num_threads) {
    assert(mat.cols == static_cast<int>(x.size()));
    y.assign(mat.rows, 0.0);
    int threads = std::max(1, num_threads);
    std::vector<std::thread> workers;
    workers.reserve(threads);
    int rows_per_thread = (mat.rows + threads - 1) / threads;
    for (int t = 0; t < threads; ++t) {
        int start = t * rows_per_thread;
        int end = std::min(mat.rows, start + rows_per_thread);
        workers.emplace_back([&, start, end]() {
            for (int i = start; i < end; ++i) {
                double sum = 0.0;
                for (int idx = mat.row_ptr[i]; idx < mat.row_ptr[i + 1]; ++idx) {
                    sum += mat.values[idx] * x[mat.col_idx[idx]];
                }
                y[i] = sum;
            }
        });
    }
    for (auto& w : workers) w.join();
}
