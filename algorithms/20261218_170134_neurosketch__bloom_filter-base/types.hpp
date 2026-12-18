#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include <utility>

namespace neuro {

struct BloomFilter {
    size_t m;                     // number of bits
    size_t k;                     // number of hash functions
    std::vector<bool> bits;       // bit array
    BloomFilter() = default;
    BloomFilter(size_t m_, size_t k_);
    void add(uint64_t item);
    bool possibly_contains(uint64_t item) const;
private:
    std::vector<size_t> seeds;    // per‑hash seeds
    size_t hash(uint64_t item, size_t seed) const;
};

class NeuroSketch {
public:
    NeuroSketch(size_t m, size_t k, size_t counter_width);
    void update(uint64_t key, uint32_t increment = 1);
    double estimate(uint64_t key) const;
    void train(const std::vector<std::pair<uint64_t, uint32_t>>& samples,
               size_t epochs = 500, double lr = 0.01);
private:
    BloomFilter bf;
    std::vector<uint32_t> counters;   // raw sketch counters
    double weight;                    // neural net weight (single‑layer)
    double bias;                      // neural net bias
    size_t index(uint64_t key) const; // map key to counter slot
};

} // namespace neuro
