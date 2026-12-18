#include <vector>
#include <utility>

#include "core.hpp"
#include <functional>
#include <algorithm>
#include <cmath>

namespace neuro {

BloomFilter::BloomFilter(size_t m_, size_t k_) : m(m_), k(k_), bits(m_, false), seeds(k_) {
    // deterministic seeds: 0,1,2,...
    for (size_t i = 0; i < k; ++i) seeds[i] = i + 0x9e3779b97f4a7c15ULL;
}

size_t BloomFilter::hash(uint64_t item, size_t seed) const {
    // Simple 64‑bit mix (splitmix64)
    uint64_t z = item + seed;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return static_cast<size_t>(z % m);
}

void BloomFilter::add(uint64_t item) {
    for (size_t i = 0; i < k; ++i) {
        bits[hash(item, seeds[i])] = true;
    }
}

bool BloomFilter::possibly_contains(uint64_t item) const {
    for (size_t i = 0; i < k; ++i) {
        if (!bits[hash(item, seeds[i])]) return false;
    }
    return true;
}

// -------------------------------------------------------------------------

NeuroSketch::NeuroSketch(size_t m, size_t k, size_t counter_width)
    : bf(m, k), counters(counter_width, 0), weight(1.0), bias(0.0) {}

size_t NeuroSketch::index(uint64_t key) const {
    // Simple modulo mapping; deterministic.
    return static_cast<size_t>(key % counters.size());
}

void NeuroSketch::update(uint64_t key, uint32_t increment) {
    bf.add(key);
    size_t idx = index(key);
    counters[idx] = static_cast<uint32_t>(counters[idx] + increment);
}

double NeuroSketch::estimate(uint64_t key) const {
    if (!bf.possibly_contains(key)) return 0.0;
    size_t idx = index(key);
    double raw = static_cast<double>(counters[idx]);
    // Single‑layer linear model: y = weight * raw + bias
    double corrected = weight * raw + bias;
    return corrected > 0.0 ? corrected : 0.0;
}

void NeuroSketch::train(const std::vector<std::pair<uint64_t, uint32_t>>& samples,
                        size_t epochs, double lr) {
    // Stochastic gradient descent on mean squared error.
    for (size_t e = 0; e < epochs; ++e) {
        for (const auto& p : samples) {
            uint64_t key = p.first;
            double target = static_cast<double>(p.second);
            double pred = estimate(key);
            double error = pred - target;
            // Gradient w.r.t weight and bias.
            double grad_w = 2.0 * error * static_cast<double>(counters[index(key)]);
            double grad_b = 2.0 * error;
            weight -= lr * grad_w;
            bias   -= lr * grad_b;
        }
    }
}

} // namespace neuro
