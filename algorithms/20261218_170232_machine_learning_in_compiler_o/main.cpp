#include <stdexcept>

#include <iostream>
#include <vector>
#include <cassert>
#include "core.cpp" // Direct inclusion for single‑translation‑unit simplicity

void test_basic_training() {
    // Simple rule: apply unroll (1) if tripCount > 10, else 0
    std::vector<FeatureVector> data;
    std::vector<int> labels;
    for (int tc = 1; tc <= 20; ++tc) {
        FeatureVector f{static_cast<double>(tc), 5.0, 1.0};
        data.push_back(f);
        labels.push_back(tc > 10 ? 1 : 0);
    }

    LinearModel model;
    model.train(data, labels);
    double acc = model.score(data, labels);
    assert(acc > 0.95); // Should be near perfect
    // Spot checks
    assert(model.predict({12.0, 5.0, 1.0}) == 1);
    assert(model.predict({8.0, 5.0, 1.0}) == 0);
}

void test_multivariate_training() {
    // Decision: unroll if (tripCount * 0.6 + bodySize * 0.3 - nestingDepth * 0.2) > 5
    std::vector<FeatureVector> data;
    std::vector<int> labels;
    for (int i = 0; i < 100; ++i) {
        double tc = static_cast<double>(i % 15 + 1);
        double bs = static_cast<double>((i * 3) % 10 + 1);
        double nd = static_cast<double>((i * 2) % 5);
        double score = 0.6 * tc + 0.3 * bs - 0.2 * nd;
        int lbl = (score > 5.0) ? 1 : 0;
        data.push_back({tc, bs, nd});
        labels.push_back(lbl);
    }

    LinearModel model;
    model.train(data, labels);
    double acc = model.score(data, labels);
    assert(acc > 0.85); // Linear model should capture most of the pattern
}

void test_invalid_inputs() {
    LinearModel model;
    bool caught = false;
    try {
        model.train({}, {});
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);
    caught = false;
    try {
        model.score({}, {});
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);
}

int main() {
    test_basic_training();
    test_multivariate_training();
    test_invalid_inputs();
    std::cout << "All tests passed.\n";
    return 0;
}
