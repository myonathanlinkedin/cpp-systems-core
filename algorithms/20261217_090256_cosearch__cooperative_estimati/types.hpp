#pragma once

#include <cstdint>
#include <vector>
#include <array>
#include <limits>
#include <cmath>
#include <algorithm>
#include <memory>
#include <functional>
#include <string>
#include <unordered_map>
#include <map>
#include <queue>
#include <stack>
#include <deque>
#include <cassert>
#include <iostream>
#include <random>
#include <chrono>
#include <numeric>
#include <sstream>
#include <iomanip>
#include <set>
#include <tuple>

namespace codesearch {

// ---------------------------------------------------------------------------
// Configuration
// ---------------------------------------------------------------------------
struct CoSearchConfig {
    int dim = 16;
    int max_degree = 16;          // HNSW-style max neighbors per node
    int ef_construction = 64;
    int ef_search = 32;
    int m = 16;                   // base layer neighbors
    double m_alpha = 1.0;
    int memory_budget_bytes = 0;  // 0 = unlimited (all in RAM)
    int ssd_block_bytes = 4096;
    int ssd_read_latency_ns = 100000; // simulated 100us per block read
    int ssd_write_latency_ns = 200000;
    bool enable_cooperative = true; // use CoSearch cooperative estimation
    int warmup_blocks = 4;         // number of SSD blocks to prefetch/warm
    double eviction_threshold = 0.5; // LRU eviction threshold for memory
    int max_memory_nodes = 0;      // 0 = auto from memory_budget_bytes
    uint64_t rng_seed = 42;
};

// ---------------------------------------------------------------------------
// Vector type
// ---------------------------------------------------------------------------
using Vector = std::vector<float>;

// ---------------------------------------------------------------------------
// Distance metric
// ---------------------------------------------------------------------------
inline float l2_distance(const Vector& a, const Vector& b) {
    float sum = 0.0f;
    for (size_t i = 0; i < a.size(); ++i) {
        float d = a[i] - b[i];
        sum += d * d;
    }
    return sum;
}

inline float l2_distance_sq(const Vector& a, const Vector& b) {
    return l2_distance(a, b);
}

// ---------------------------------------------------------------------------
// Node representation
// ---------------------------------------------------------------------------
struct Node {
    int64_t id = -1;
    Vector vec;
    std::vector<int64_t> neighbors;  // adjacency list (flat, all layers merged for simplicity)
    int layer = 0;
    bool in_memory = true;
    int ssd_block_id = -1;           // which SSD block this node resides in
    double last_access_time = 0.0;   // for LRU
    int access_count = 0;

    Node() = default;
    Node(int64_t id_, const Vector& v) : id(id_), vec(v) {};
};

// ---------------------------------------------------------------------------
// SSD Block
// ---------------------------------------------------------------------------
struct SsdBlock {
    int block_id = -1;
    std::vector<int64_t> node_ids;   // nodes stored in this block
    bool dirty = false;
    int read_count = 0;
    int write_count = 0;

    SsdBlock() = default;
    SsdBlock(int bid) : block_id(bid) {};
};

// ---------------------------------------------------------------------------
// Search result
// ---------------------------------------------------------------------------
struct SearchResult {
    int64_t id = -1;
    float distance = std::numeric_limits<float>::max();
    bool from_memory = true;
    int ssd_reads = 0;
};

// ---------------------------------------------------------------------------
// Statistics
// ---------------------------------------------------------------------------
struct CoSearchStats {
    int total_queries = 0;
    int total_ssd_reads = 0;
    int total_ssd_writes = 0;
    int total_memory_hits = 0;
    int total_ssd_hits = 0;
    double total_search_time_ns = 0.0;
    int total_nodes_visited = 0;
    int total_cooperative_estimates = 0;
    double recall_sum = 0.0;
    double precision_sum = 0.0;
    int total_results_returned = 0;
    int total_true_positives = 0;

    void reset() {
        total_queries = 0;
        total_ssd_reads = 0;
        total_ssd_writes = 0;
        total_memory_hits = 0;
        total_ssd_hits = 0;
        total_search_time_ns = 0.0;
        total_nodes_visited = 0;
        total_cooperative_estimates = 0;
        recall_sum = 0.0;
        precision_sum = 0.0;
        total_results_returned = 0;
        total_true_positives = 0;
    };

    double avg_recall() const {
        return total_queries > 0 ? recall_sum / total_queries : 0.0;
    }
    double avg_precision() const {
        return total_queries > 0 ? precision_sum / total_queries : 0.0;
    }
    double avg_ssd_reads() const {
        return total_queries > 0 ? static_cast<double>(total_ssd_reads) / total_queries : 0.0;
    }
    double avg_search_time_ns() const {
        return total_queries > 0 ? total_search_time_ns / total_queries : 0.0;
    }
};

// ---------------------------------------------------------------------------
// Cooperative Estimation Result
// ---------------------------------------------------------------------------
struct CooperativeEstimate {
    int64_t node_id = -1;
    float estimated_distance = std::numeric_limits<float>::max();
    float confidence = 0.0f;  // 0.0 to 1.0
    bool is_exact = false;
    int source = 0; // 0=memory, 1=ssd, 2=estimate
};

// ---------------------------------------------------------------------------
// Test data helper
// ---------------------------------------------------------------------------
struct TestData {
    std::vector<Vector> vectors;
    std::vector<int64_t> ids;
    std::vector<std::vector<int64_t>> ground_truth; // for each query, top-k true neighbors
    std::vector<Vector> queries;
    int k = 10;

    TestData() = default;
};

// ---------------------------------------------------------------------------
// Forward declaration
// ---------------------------------------------------------------------------
class CoSearchEngine;

} // namespace codesearch
