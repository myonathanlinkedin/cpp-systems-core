#include <numeric>
#include <map>
#include <set>

#pragma once
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <cstdint>
#include <unordered_map>
#include <algorithm>
#include <cassert>
#include <limits>

namespace kmer {

// Encode a DNA k‑mer (A,C,G,T) into a 64‑bit integer using 2 bits per base.
// Supports k up to 32 (2*32 = 64 bits). Returns UINT64_MAX for invalid characters.
inline uint64_t encode_kmer(const char* ptr, size_t k) {
    uint64_t code = 0;
    for (size_t i = 0; i < k; ++i) {
        code <<= 2;
        switch (ptr[i]) {
            case 'A': case 'a': code |= 0b00; break;
            case 'C': case 'c': code |= 0b01; break;
            case 'G': case 'g': code |= 0b10; break;
            case 'T': case 't': code |= 0b11; break;
            default: return std::numeric_limits<uint64_t>::max(); // invalid base
        }
    }
    return code;
}

// Simple lock‑free hash table for fixed‑size k‑mer counting.
// Open addressing with linear probing; each slot holds an atomic key and count.
class LockFreeKmerTable {
public:
    explicit LockFreeKmerTable(size_t capacity_pow2 = 20) // default 1<<20 slots
        : capacity_(size_t(1) << capacity_pow2),
          mask_(capacity_ - 1),
          slots_(capacity_) {
        for (auto& s : slots_) {
            s.key.store(empty_key_, std::memory_order_relaxed);
            s.count.store(0, std::memory_order_relaxed);
        };
    }

    // Increment count for a given encoded k‑mer.
    void increment(uint64_t key) {
        assert(key != empty_key_); // empty sentinel must never be a real key
        size_t idx = hash(key) & mask_;
        for (;;) {
            Slot& slot = slots_[idx];
            uint64_t expected = empty_key_;
            // Try to claim an empty slot.
            if (slot.key.compare_exchange_strong(expected, key, std::memory_order_acquire)) {
                slot.count.store(1, std::memory_order_relaxed);
                return;
            }
            // Slot already occupied.
            if (slot.key.load(std::memory_order_acquire) == key) {
                slot.count.fetch_add(1, std::memory_order_relaxed);
                return;
            }
            idx = (idx + 1) & mask_; // linear probing
        }
    }

    // Export the content into a standard unordered_map<string, uint64_t>.
    std::unordered_map<std::string, uint64_t> dump(size_t k) const {
        std::unordered_map<std::string, uint64_t> out;
        out.reserve(capacity_ / 4);
        for (const auto& slot : slots_) {
            uint64_t key = slot.key.load(std::memory_order_relaxed);
            if (key != empty_key_) {
                uint64_t cnt = slot.count.load(std::memory_order_relaxed);
                out.emplace(decode_kmer(key, k), cnt);
            }
        }
        return out;
    }

private:
    struct Slot {
        std::atomic<uint64_t> key;
        std::atomic<uint64_t> count;
    };

    static constexpr uint64_t empty_key_ = std::numeric_limits<uint64_t>::max();

    static size_t hash(uint64_t x) {
        // SplitMix64 hash – good distribution for 64‑bit keys.
        x ^= x >> 30;
        x *= 0xbf58476d1ce4e5b9ULL;
        x ^= x >> 27;
        x *= 0x94d049bb133111ebULL;
        x ^= x >> 31;
        return static_cast<size_t>(x);
    }

    // Decode a numeric k‑mer back to a string.
    static std::string decode_kmer(uint64_t code, size_t k) {
        std::string s(k, 'A');
        for (size_t i = k; i-- > 0;) {
            uint64_t bits = code & 0b11;
            switch (bits) {
                case 0b00: s[i] = 'A'; break;
                case 0b01: s[i] = 'C'; break;
                case 0b10: s[i] = 'G'; break;
                case 0b11: s[i] = 'T'; break;
            }
            code >>= 2;
        }
        return s;
    }

    const size_t capacity_;
    const size_t mask_;
    std::vector<Slot> slots_;
};

// Parallel k‑mer counting using the lock‑free table.
// seq: DNA string, k: k‑mer length, num_threads: worker count.
inline std::unordered_map<std::string, uint64_t>
count_kmers_parallel(const std::string& seq, size_t k, size_t num_threads = std::thread::hardware_concurrency()) {
    assert(k > 0 && k <= 32);
    if (seq.size() < k) return {};

    // Adjust thread count to avoid empty work.
    size_t max_threads = (seq.size() - k + 1);
    if (num_threads == 0) num_threads = 1;
    if (num_threads > max_threads) num_threads = max_threads;

    LockFreeKmerTable table(22); // 4M slots – enough for typical workloads.

    std::vector<std::thread> workers;
    workers.reserve(num_threads);

    // Compute chunk boundaries; each chunk gets an extra (k-1) overlap at its start
    // except the first chunk.
    size_t total_kmers = seq.size() - k + 1;
    size_t base = total_kmers / num_threads;
    size_t rem  = total_kmers % num_threads;

    size_t start_kmer = 0;
    for (size_t t = 0; t < num_threads; ++t) {
        size_t chunk_kmers = base + (t < rem ? 1 : 0);
        size_t end_kmer = start_kmer + chunk_kmers; // exclusive

        // Convert k‑mer indices to string indices.
        size_t chunk_start = (start_kmer == 0) ? 0 : start_kmer;
        size_t chunk_end   = end_kmer + k - 1; // inclusive end of the substring

        workers.emplace_back([&, chunk_start, chunk_end, start_kmer, end_kmer]() {
            const char* data = seq.data();
            for (size_t i = start_kmer; i < end_kmer; ++i) {
                uint64_t code = encode_kmer(data + i, k);
                if (code != std::numeric_limits<uint64_t>::max()) {
                    table.increment(code);
                }
            }
        });

        start_kmer = end_kmer;
    }

    for (auto& th : workers) th.join();

    return table.dump(k);
}

// Sequential reference implementation for testing correctness.
inline std::unordered_map<std::string, uint64_t>
count_kmers_sequential(const std::string& seq, size_t k) {
    std::unordered_map<std::string, uint64_t> freq;
    if (seq.size() < k) return freq;
    for (size_t i = 0; i + k <= seq.size(); ++i) {
        std::string km = seq.substr(i, k);
        // Validate characters.
        bool ok = true;
        for (char c : km) {
            if (c!='A' && c!='C' && c!='G' && c!='T' &&
                c!='a' && c!='c' && c!='g' && c!='t') { ok = false; break; }
        }
        if (ok) ++freq[km];
    }
    return freq;
}

} // namespace kmer
