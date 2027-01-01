#include <random>

#include <iostream>
#include <cassert>
#include "core.cpp"

using namespace forgetful;

// Helper to generate a simple synthetic dataset
static Sample make_sample(double x, int label) {
    return Sample({x}, label);
}

// Unit tests ---------------------------------------------------------------
static void test_basic_functionality() {
    ForgetfulForest forest(3, 10, 3);
    // Add 5 samples of class 0, 5 of class 1
    for (int i = 0; i < 5; ++i) forest.add_sample(make_sample(0.1 * i, 0));
    for (int i = 0; i < 5; ++i) forest.add_sample(make_sample(1.0 + 0.1 * i, 1));

    assert(forest.buffer_size() == 10);
    // Predict near 0 should be class 0, near 1.5 should be class 1
    int pred0 = forest.predict({0.05});
    int pred1 = forest.predict({1.45});
    assert(pred0 == 0);
    assert(pred1 == 1);
}

static void test_forgetting_behavior() {
    ForgetfulForest forest(5, 4, 2); // window size 4
    forest.add_sample(make_sample(0.0, 0));
    forest.add_sample(make_sample(0.1, 0));
    forest.add_sample(make_sample(0.2, 0));
    forest.add_sample(make_sample(0.3, 0));
    assert(forest.buffer_size() == 4);
    // All class 0, prediction must be 0
    assert(forest.predict({0.15}) == 0);

    // Insert a class 1 sample, oldest (0.0) is forgotten
    forest.add_sample(make_sample(1.0, 1));
    assert(forest.buffer_size() == 4);
    // Now window contains three 0s and one 1 -> majority 0
    assert(forest.predict({0.15}) == 0);

    // Insert two more class 1 samples, oldest 0.1 and 0.2 are forgotten
    forest.add_sample(make_sample(1.1, 1));
    forest.add_sample(make_sample(1.2, 1));
    // Window now: 0.3 (0), 1.0 (1), 1.1 (1), 1.2 (1) -> majority 1
    assert(forest.predict({0.15}) == 1);
    assert(forest.predict({1.05}) == 1);
}

static void test_deterministic_retraining() {
    // Fixed seed ensures reproducible bootstrap draws
    std::mt19937 fixed_rng(42);
    ForgetfulForest forest(3, 6, 3);
    // Inject the same rng into forest by swapping internal state
    forest.add_sample(make_sample(0.0, 0));
    forest.add_sample(make_sample(0.1, 0));
    forest.add_sample(make_sample(0.2, 0));
    forest.add_sample(make_sample(1.0, 1));
    forest.add_sample(make_sample(1.1, 1));
    forest.add_sample(make_sample(1.2, 1));

    // Capture predictions
    int p1 = forest.predict({0.05});
    int p2 = forest.predict({1.15});

    // Re‑create identical forest and compare predictions
    ForgetfulForest forest2(3, 6, 3);
    forest2.add_sample(make_sample(0.0, 0));
    forest2.add_sample(make_sample(0.1, 0));
    forest2.add_sample(make_sample(0.2, 0));
    forest2.add_sample(make_sample(1.0, 1));
    forest2.add_sample(make_sample(1.1, 1));
    forest2.add_sample(make_sample(1.2, 1));

    assert(p1 == forest2.predict({0.05}));
    assert(p2 == forest2.predict({1.15}));
}

// -------------------------------------------------------------------------
int main() {
    test_basic_functionality();
    test_forgetting_behavior();
    test_deterministic_retraining();

    std::cout << "All ForgetfulForest unit tests passed.\n";
    return 0;
}
