#include <vector>
#include <utility>
#include <cmath>

#include "types.hpp"
#include "core.hpp"
#include <iostream>
#include <random>
#include <cassert>
#include <algorithm>

using namespace neuro;

int main() {
    // ---------- BloomFilter basic sanity ----------
    {
        BloomFilter bf(1024, 3);
        uint64_t a = 0xdeadbeef;
        uint64_t b = 0xcafebabe;
        assert(!bf.possibly_contains(a));
        bf.add(a);
        assert(bf.possibly_contains(a));
        // b not added – false positive probability low for this size.
        // Run many trials to ensure low false‑positive rate.
        size_t false_pos = 0;
        for (uint64_t i = 0; i < 10000; ++i) {
            if (bf.possibly_contains(i + 1'000'000ULL)) ++false_pos;
        }
        double fp_rate = static_cast<double>(false_pos) / 10000.0;
        assert(fp_rate < 0.1); // generous bound
    }

    // ---------- NeuroSketch functional test ----------
    {
        const size_t bloom_bits = 8192;
        const size_t bloom_hashes = 4;
        const size_t counter_width = 2048;
        NeuroSketch sketch(bloom_bits, bloom_hashes, counter_width);

        // Simulated traffic: keys with true counts.
        std::vector<std::pair<uint64_t, uint32_t>> true_counts;
        std::mt19937_64 rng(42);
        std::uniform_int_distribution<uint64_t> key_dist(1, 1'000'000);
        std::uniform_int_distribution<uint32_t> cnt_dist(1, 20);

        for (size_t i = 0; i < 500; ++i) {
            uint64_t k = key_dist(rng);
            uint32_t c = cnt_dist(rng);
            true_counts.emplace_back(k, c);
            for (uint32_t j = 0; j < c; ++j) sketch.update(k);
        }

        // Before training, raw estimates are biased low due to collisions.
        double mae_before = 0.0;
        for (const auto& p : true_counts) {
            double est = sketch.estimate(p.first);
            mae_before += std::abs(est - static_cast<double>(p.second));
        }
        mae_before /= true_counts.size();

        // Train the linear correction model.
        sketch.train(true_counts, 200, 0.0005);

        // After training, error should shrink.
        double mae_after = 0.0;
        for (const auto& p : true_counts) {
            double est = sketch.estimate(p.first);
            mae_after += std::abs(est - static_cast<double>(p.second));
        }
        mae_after /= true_counts.size();

        std::cout << "MAE before training: " << mae_before << "\n";
        std::cout << "MAE after  training: " << mae_after << "\n";

        assert(mae_after < mae_before);
        // Ensure non‑negative estimates.
        for (const auto& p : true_counts) {
            assert(sketch.estimate(p.first) >= 0.0);
        }
    }

    std::cout << "All tests passed.\n";
    return 0;
}
