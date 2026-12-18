#include <vector>
#include <cassert>
#include <cmath>
#include <stdexcept>

struct FeatureVector {
    double tripCount;
    double bodySize;
    double nestingDepth;
};

struct LinearModel {
    std::vector<double> weights; // size 3
    double bias = 0.0;

    // Train using ordinary least squares (normal equation)
    void train(const std::vector<FeatureVector>& X, const std::vector<int>& y) {
        if (X.empty() || y.empty() || X.size() != y.size())
            throw std::invalid_argument("Mismatched or empty training data");

        const size_t n = X.size();
        const size_t d = 3; // number of features

        // Build design matrix with bias column
        std::vector<std::vector<double>> A(d + 1, std::vector<double>(d + 1, 0.0));
        std::vector<double> b(d + 1, 0.0);

        for (size_t i = 0; i < n; ++i) {
            const FeatureVector& f = X[i];
            double yi = static_cast<double>(y[i]);

            // Column 0 is bias (value 1)
            std::vector<double> row = {1.0, f.tripCount, f.bodySize, f.nestingDepth};

            for (size_t r = 0; r <= d; ++r) {
                for (size_t c = 0; c <= d; ++c) {
                    A[r][c] += row[r] * row[c];
                }
                b[r] += row[r] * yi;
            }
        }

        // Solve A * w = b for w (including bias)
        std::vector<double> solution = solveLinearSystem(A, b);
        bias = solution[0];
        weights.assign(solution.begin() + 1, solution.end());
    }

    // Predict binary label (0 or 1) using 0.5 threshold
    int predict(const FeatureVector& x) const {
        double linear = bias
            + weights[0] * x.tripCount
            + weights[1] * x.bodySize
            + weights[2] * x.nestingDepth;
        return (linear >= 0.5) ? 1 : 0;
    }

    // Return classification accuracy in [0,1]
    double score(const std::vector<FeatureVector>& X, const std::vector<int>& y) const {
        if (X.empty() || y.empty() || X.size() != y.size())
            throw std::invalid_argument("Mismatched or empty evaluation data");
        size_t correct = 0;
        for (size_t i = 0; i < X.size(); ++i) {
            if (predict(X[i]) == y[i])
                ++correct;
        }
        return static_cast<double>(correct) / X.size();
    }

private:
    // Gaussian elimination with partial pivoting
    static std::vector<double> solveLinearSystem(std::vector<std::vector<double>> A,
                                                 std::vector<double> b) {
        const size_t n = A.size();
        for (size_t i = 0; i < n; ++i) {
            // Pivot
            size_t pivot = i;
            for (size_t row = i + 1; row < n; ++row) {
                if (std::fabs(A[row][i]) > std::fabs(A[pivot][i]))
                    pivot = row;
            }
            if (std::fabs(A[pivot][i]) < 1e-12)
                throw std::runtime_error("Singular matrix in linear solve");

            if (pivot != i) {
                std::swap(A[pivot], A[i]);
                std::swap(b[pivot], b[i]);
            }

            // Eliminate
            double diag = A[i][i];
            for (size_t col = i; col < n; ++col)
                A[i][col] /= diag;
            b[i] /= diag;

            for (size_t row = 0; row < n; ++row) {
                if (row == i) continue;
                double factor = A[row][i];
                for (size_t col = i; col < n; ++col)
                    A[row][col] -= factor * A[i][col];
                b[row] -= factor * b[i];
            }
        }
        return b; // now contains solution vector
    }
};
