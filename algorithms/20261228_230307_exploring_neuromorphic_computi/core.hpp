#pragma once

#include <vector>
#include "types.hpp"

namespace snn {

class Neuron {
public:
    Neuron(double threshold = 1.0, double decay = 0.1);
    void receive(double weight);
    // Returns true if a spike occurred; appends spike to out_spikes if so.
    bool step(double dt, double current_time, std::vector<Spike>& out_spikes);
    void reset();

private:
    double membrane_potential_;
    double threshold_;
    double decay_;
};

class Synapse {
public:
    Synapse(std::size_t pre, std::size_t post, double weight);
    std::size_t pre() const;
    std::size_t post() const;
    double weight() const;

private:
    std::size_t pre_;
    std::size_t post_;
    double weight_;
};

class Network {
public:
    explicit Network(double dt = 0.1);
    std::size_t add_neuron(double threshold = 1.0, double decay = 0.1);
    void connect(std::size_t pre, std::size_t post, double weight);
    void stimulate(std::size_t neuron_id, double weight);
    std::vector<Spike> run(double duration);

private:
    double dt_;
    std::vector<Neuron> neurons_;
    std::vector<Synapse> synapses_;
    // outgoing_[i] holds indices into synapses_ of all synapses with pre == i
    std::vector<std::vector<std::size_t>> outgoing_;
};

} // namespace snn
