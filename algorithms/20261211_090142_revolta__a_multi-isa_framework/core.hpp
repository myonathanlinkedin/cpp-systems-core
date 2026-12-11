#pragma once
#include <vector>
#include <memory>
#include <string>
#include "types.hpp"

namespace revolta {

class ISAInterface {
public:
    virtual ~ISAInterface() = default;
    virtual std::string name() const = 0;
    // Kernel receives an input vector and returns an output vector
    virtual std::vector<double> runKernel(const std::vector<double>& input) const = 0;
};

class KernelVerifier {
public:
    explicit KernelVerifier(double tolerance = 1e-6);
    void addISA(std::unique_ptr<ISAInterface> isa);
    TestResult verify(const std::vector<double>& input) const;
private:
    std::vector<std::unique_ptr<ISAInterface>> isas_;
    double tol_;
};

} // namespace revolta
