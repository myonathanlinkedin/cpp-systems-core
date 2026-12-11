#include <vector>
#include <memory>

#include "core.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <sstream>

namespace revolta {

KernelVerifier::KernelVerifier(double tolerance) : tol_(tolerance) {}

void KernelVerifier::addISA(std::unique_ptr<ISAInterface> isa) {
    assert(isa);
    isas_.push_back(std::move(isa));
}

TestResult KernelVerifier::verify(const std::vector<double>& input) const {
    if (isas_.empty()) {
        return {false, "No ISA registered"};
    }

    std::vector<std::vector<double>> outputs;
    outputs.reserve(isas_.size());

    for (const auto& isa : isas_) {
        outputs.push_back(isa->runKernel(input));
    }

    const auto& reference = outputs.front();

    for (size_t i = 1; i < outputs.size(); ++i) {
        const auto& cur = outputs[i];
        if (cur.size() != reference.size()) {
            std::ostringstream oss;
            oss << "Size mismatch between " << isas_.front()->name()
                << " and " << isas_[i]->name();
            return {false, oss.str()};
        }
        for (size_t j = 0; j < cur.size(); ++j) {
            if (std::fabs(cur[j] - reference[j]) > tol_) {
                std::ostringstream oss;
                oss << "Value mismatch at index " << j << " between "
                    << isas_.front()->name() << " and " << isas_[i]->name()
                    << " (diff=" << std::fabs(cur[j] - reference[j]) << ")";
                return {false, oss.str()};
            }
        }
    }
    return {true, "All ISAs produce matching results"};
}

} // namespace revolta
