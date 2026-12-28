#include <vector>

#include "core.hpp"
#include <algorithm>

namespace snn {

// ---------- Neuron ----------
Neuron::Neuron(double threshold, double decay)
    : membrane_potential_(0.0), threshold_(threshold), decay_(decay) {}

void Neuron::receive(double weight) {
    membrane_potential_ += weight;
}

bool Neuron::step(double dt, double current_time, std::vector<Spike>& out_spikes) {
    // Leaky decay
    membrane_potential_ -= decay_ * dt;
    if (membrane_potential_ < 0.0) membrane_potential_ = 0.0;

    if (membrane_potential_ >= threshold_) {
        // Fire spike
        out_spikes.push_back({static_cast<std::size_t>(-1), current_time}); // placeholder id, will be set by Network
        membrane_potential_ = 0.0; // reset after spike
        return true;
    }
    return false;
}

void Neuron::reset() {
    membrane_potential_ = 0.0;
}

// ---------- Synapse ----------
Synapse::Synapse(std::size_t pre, std::size_t post, double weight)
    : pre_(pre), post_(post), weight_(weight) {}

std::size_t Synapse::pre() const { return pre_; }
std::size_t Synapse::post() const { return post_; }
double Synapse::weight() const { return weight_; }

// ---------- Network ----------
Network::Network(double dt) : dt_(dt) {}

std::size_t Network::add_neuron(double threshold, double decay) {
    neurons_.emplace_back(threshold, decay);
    outgoing_.emplace_back(); // empty adjacency list for new neuron
    return neurons_.size() - 1;
}

void Network::connect(std::size_t pre, std::size_t post, double weight) {
    if (pre >= neurons_.size() || post >= neurons_.size()) return;
    synapses_.emplace_back(pre, post, weight);
    outgoing_[pre].push_back(synapses_.size() - 1);
}

void Network::stimulate(std::size_t neuron_id, double weight) {
    if (neuron_id >= neurons_.size()) return;
    neurons_[neuron_id].receive(weight);
}

std::vector<Spike> Network::run(double duration) {
    std::vector<Spike> recorded_spikes;
    const std::size_t steps = static_cast<std::size_t>(duration / dt_ + 0.5);
    double current_time = 0.0;

    for (std::size_t step = 0; step < steps; ++step) {
        // 1. Let each neuron evolve and possibly fire.
        std::vector<Spike> step_spikes;
        for (std::size_t nid = 0; nid < neurons_.size(); ++nid) {
            if (neurons_[nid].step(dt_, current_time, step_spikes)) {
                // Replace placeholder id with actual neuron id.
                step_spikes.back().neuron_id = nid;
            }
        }

        // 2. Propagate spikes through synapses.
        for (const auto& sp : step_spikes) {
            const auto& outs = outgoing_[sp.neuron_id];
            for (std::size_t syn_idx : outs) {
                const Synapse& syn = synapses_[syn_idx];
                neurons_[syn.post()].receive(syn.weight());
            }
        }

        // 3. Record spikes.
        recorded_spikes.insert(recorded_spikes.end(),
                               step_spikes.begin(),
                               step_spikes.end());

        current_time += dt_;
    }

    return recorded_spikes;
}

} // namespace snn
