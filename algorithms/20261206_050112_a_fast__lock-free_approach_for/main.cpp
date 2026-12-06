#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <cassert>
#include "core.cpp" // bring in declarations/definitions

using namespace kmer;

void test_small_sequence() {
    std::string dna = "ACGTACGT";
    size_t k = 3;
    auto seq_res = count_kmers_sequential(dna, k);
    auto par_res = count_kmers_parallel(dna, k, 2);
    assert(seq_res == par_res);
}

void test_invalid_characters() {
    std::string dna = "ACGTNXACG";
    size_t k = 2;
    auto seq_res = count_kmers_sequential(dna, k);
    auto par_res = count_kmers_parallel(dna, k, 3);
    // Invalid k‑mers (containing N or X) are ignored in both implementations.
    assert(seq_res == par_res);
}

void test_large_random() {
    // Generate a deterministic pseudo‑random DNA string.
    const size_t len = 1'000'0;
    const size_t k = 5;
    std::string dna;
    dna.reserve(len);
    const char bases[4] = {'A','C','G','T'};
    uint64_t seed = 0x9e3779b97f4a7c15ULL;
    for (size_t i = 0; i < len; ++i) {
        seed ^= seed << 13;
        seed ^= seed >> 7;
        seed ^= seed << 17;
        dna.push_back(bases[seed % 4]);
    }
    auto seq_res = count_kmers_sequential(dna, k);
    auto par_res = count_kmers_parallel(dna, k, 8);
    assert(seq_res == par_res);
}

int main() {
    std::cout << "Running k‑mer counting unit tests...\n";
    test_small_sequence();
    test_invalid_characters();
    test_large_random();
    std::cout << "All tests passed.\n";
    return 0;
}
