#include <cmath>

#include <iostream>
#include <vector>
#include <cassert>
#include "types.hpp"
#include "core.hpp"

using namespace snn;

void test_single_neuron_spike() {
    Network net(0.1);
    std::size_t n0 = net.add_neuron(1.0, 0.0); // no decay
    net.stimulate(n0, 1.2); // exceed threshold immediately
    auto spikes = net.run(0.5);
    assert(spikes.size() == 1);
    assert(spikes[0].neuron_id == n0);
    assert(std::abs(spikes[0].time - 0.0) < 1e-9);
}

void test_two_neuron_propagation() {
    Network net(0.1);
    std::size_t n0 = net.add_neuron(1.0, 0.0);
    std::size_t n1 = net.add_neuron(1.0, 0.0);
    net.connect(n0, n1, 0.6); // subthreshold weight
    net.stimulate(n0, 1.0);
    auto spikes = net.run(0.5);
    // n0 should fire once, n1 should not fire.
    assert(spikes.size() == 1);
    assert(spikes[0].neuron_id == n0);
}

void test_two_neuron_chain() {
    Network net(0.1);
    std::size_t n0 = net.add_neuron(1.0, 0.0);
    std::size_t n1 = net.add_neuron(0.5, 0.0);
    net.connect(n0, n1, 0.6); // enough to trigger n1
    net.stimulate(n0, 1.0);
    auto spikes = net.run(0.5);
    // Expect n0 fires at t=0, n1 fires at t=0.1 (next step)
    assert(spikes.size() == 2);
    assert(spikes[0].neuron_id == n0);
    assert(std::abs(spikes[0].time - 0.0) < 1e-9);
    assert(spikes[1].neuron_id == n1);
    assert(std::abs(spikes[1].time - 0.1) < 1e-9);
}

void test_decay_prevents_spike() {
    Network net(0.1);
    std::size_t n0 = net.add_neuron(1.0, 5.0); // strong decay
    net.stimulate(n0, 0.9); // below threshold
    auto spikes = net.run(0.5);
    // Decay should bring potential to zero before reaching threshold.
    assert(spikes.empty());
}

int main() {
    test_single_neuron_spike();
    test_two_neuron_propagation();
    test_two_neuron_chain();
    test_decay_prevents_spike();

    std::cout << "All SNN unit tests passed.\n";
    return 0;
}
