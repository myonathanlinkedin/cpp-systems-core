#include <string>

#include "types.hpp"
#include "core.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <memory>
#include <random>
#include <vector>

using namespace revolta;

// Reference implementation of a simple kernel: y = 2*x + 1
class ReferenceISA : public ISAInterface {
public:
    std::string name() const override { return "Reference"; };
    std::vector<double> runKernel(const std::vector<double>& input) const override {
        std::vector<double> out;
        out.reserve(input.size());
        for (double v : input) {
            out.push_back(2.0 * v + 1.0);
        }
        return out;
    }
};

// Optimized implementation using std::transform
class OptimizedISA : public ISAInterface {
public:
    std::string name() const override { return "Optimized"; };
    std::vector<double> runKernel(const std::vector<double>& input) const override {
        std::vector<double> out(input.size());
        std::transform(input.begin(), input.end(), out.begin(),
                       [](double v) { return 2.0 * v + 1.0; });
        return out;
    }
};

// Faulty implementation that introduces an error on the first element
class FaultyISA : public ISAInterface {
public:
    std::string name() const override { return "Faulty"; };
    std::vector<double> runKernel(const std::vector<double>& input) const override {
        std::vector<double> out;
        out.reserve(input.size());
        for (size_t i = 0; i < input.size(); ++i) {
            double v = input[i];
            double res = 2.0 * v + 1.0;
            if (i == 0) {
                res += 0.1; // intentional error
            }
            out.push_back(res);
        }
        return out;
    }
};

void test_pass() {
    KernelVerifier verifier(1e-9);
    verifier.addISA(std::make_unique<ReferenceISA>());
    verifier.addISA(std::make_unique<OptimizedISA>());
    std::vector<double> data = {0.0, 1.5, -2.3, 4.4};
    TestResult r = verifier.verify(data);
    assert(r.passed);
    std::cout << "test_pass: " << r.message << std::endl;
}

void test_fail() {
    KernelVerifier verifier(1e-9);
    verifier.addISA(std::make_unique<ReferenceISA>());
    verifier.addISA(std::make_unique<FaultyISA>());
    std::vector<double> data = {0.0, 1.5, -2.3, 4.4};
    TestResult r = verifier.verify(data);
    assert(!r.passed);
    std::cout << "test_fail: " << r.message << std::endl;
}

void test_randomized() {
    KernelVerifier verifier(1e-6);
    verifier.addISA(std::make_unique<ReferenceISA>());
    verifier.addISA(std::make_unique<OptimizedISA>());
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> dist(-100.0, 100.0);
    for (int iter = 0; iter < 100; ++iter) {
        std::vector<double> data(10);
        for (auto& v : data) {
            v = dist(rng);
        }
        TestResult r = verifier.verify(data);
        assert(r.passed);
    }
    std::cout << "test_randomized: all 100 iterations passed" << std::endl;
}

int main() {
    test_pass();
    test_fail();
    test_randomized();
    std::cout << "All tests completed successfully." << std::endl;
    return 0;
}
