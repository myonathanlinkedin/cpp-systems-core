#pragma once

#include <cstddef>

namespace snn {

struct Spike {
    std::size_t neuron_id;
    double time;
};

} // namespace snn
