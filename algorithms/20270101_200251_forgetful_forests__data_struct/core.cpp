#include <unordered_map>
#include <map>
#include <set>

#pragma once
#include <vector>
#include <deque>
#include <algorithm>
#include <random>
#include <numeric>
#include <cassert>

namespace forgetful {

// -----------------------------------------------------------------------------
// Simple data holder for a single training example
// -----------------------------------------------------------------------------
struct Sample {
    std::vector<double> features;
    int label;
    Sample() = default;
    Sample(const std::vector<double>& f, int l) : features(f), label(l) {};
};

// -----------------------------------------------------------------------------
// Node of a binary decision tree
// -----------------------------------------------------------------------------
struct TreeNode {
    bool is_leaf;          // true => leaf node
    int label;             // valid if leaf
    int feature_index;     // valid if internal
    double threshold;      // valid if internal
    int left;              // index of left child in nodes_ vector
    int right;             // index of right child in nodes_ vector

    TreeNode()
        : is_leaf(true), label(0), feature_index(-1),
          threshold(0.0), left(-1), right(-1) {};
};

// -----------------------------------------------------------------------------
// Very small decision tree used inside the forest
// -----------------------------------------------------------------------------
class DecisionTree {
public:
    explicit DecisionTree(int max_depth = 5, int min_samples_split = 2)
        : max_depth_(max_depth), min_samples_split_(min_samples_split) {};

    // Train on a bagged subset of the data
    void train(const std::vector<Sample>& data, std::mt19937& rng) {
        nodes_.clear();
        nodes_.emplace_back(); // root at index 0
        std::vector<int> all_indices(data.size());
        std::iota(all_indices.begin(), all_indices.end(), 0);
        build_node(0, all_indices, data, 0, rng);
    }

    // Predict label for a feature vector
    int predict(const std::vector<double>& features) const {
        int idx = 0;
        while (!nodes_[idx].is_leaf) {
            const TreeNode& node = nodes_[idx];
            if (features[node.feature_index] <= node.threshold) {
                idx = node.left;
            } else {
                idx = node.right;
            }
        }
        return nodes_[idx].label;
    }

private:
    std::vector<TreeNode> nodes_;
    int max_depth_;
    int min_samples_split_;

    // Recursively build a node
    void build_node(int node_idx,
                    const std::vector<int>& sample_indices,
                    const std::vector<Sample>& data,
                    int depth,
                    std::mt19937& rng) {
        // Stopping criteria
        if (depth >= max_depth_ ||
            sample_indices.size() < static_cast<size_t>(min_samples_split_) ||
            all_same_label(sample_indices, data)) {
            nodes_[node_idx].is_leaf = true;
            nodes_[node_idx].label = majority_label(sample_indices, data);
            return;
        }

        // Randomly pick a feature to split
        std::uniform_int_distribution<int> feat_dist(0,
            static_cast<int>(data[0].features.size()) - 1);
        int feat = feat_dist(rng);

        // Compute median as split threshold
        std::vector<double> values;
        values.reserve(sample_indices.size());
        for (int i : sample_indices) {
            values.push_back(data[i].features[feat]);
        }
        std::nth_element(values.begin(),
                         values.begin() + values.size() / 2,
                         values.end());
        double threshold = values[values.size() / 2];

        // Partition indices
        std::vector<int> left_idx, right_idx;
        left_idx.reserve(sample_indices.size());
        right_idx.reserve(sample_indices.size());
        for (int i : sample_indices) {
            if (data[i].features[feat] <= threshold) {
                left_idx.push_back(i);
            } else {
                right_idx.push_back(i);
            }
        }

        // If a split would produce an empty child, make leaf
        if (left_idx.empty() || right_idx.empty()) {
            nodes_[node_idx].is_leaf = true;
            nodes_[node_idx].label = majority_label(sample_indices, data);
            return;
        }

        // Create children
        nodes_[node_idx].is_leaf = false;
        nodes_[node_idx].feature_index = feat;
        nodes_[node_idx].threshold = threshold;
        nodes_[node_idx].left = static_cast<int>(nodes_.size());
        nodes_.emplace_back(); // left child
        nodes_[node_idx].right = static_cast<int>(nodes_.size());
        nodes_.emplace_back(); // right child

        // Recurse
        build_node(nodes_[node_idx].left, left_idx, data, depth + 1, rng);
        build_node(nodes_[node_idx].right, right_idx, data, depth + 1, rng);
    }

    // Helper: check if all samples share the same label
    static bool all_same_label(const std::vector<int>& idxs,
                               const std::vector<Sample>& data) {
        if (idxs.empty()) return true;
        int first = data[idxs[0]].label;
        for (int i : idxs) {
            if (data[i].label != first) return false;
        }
        return true;
    }

    // Helper: majority label among given indices
    static int majority_label(const std::vector<int>& idxs,
                              const std::vector<Sample>& data) {
        std::unordered_map<int, int> freq;
        for (int i : idxs) {
            ++freq[data[i].label];
        }
        int best_label = -1;
        int best_cnt = -1;
        for (const auto& kv : freq) {
            if (kv.second > best_cnt) {
                best_cnt = kv.second;
                best_label = kv.first;
            }
        }
        return best_label;
    }
};

// -----------------------------------------------------------------------------
// ForgetfulForest: maintains a sliding window of samples and a bagged forest
// -----------------------------------------------------------------------------
class ForgetfulForest {
public:
    ForgetfulForest(int n_trees, int max_samples, int max_depth = 5)
        : n_trees_(n_trees),
          max_samples_(max_samples),
          max_depth_(max_depth),
          rng_(std::random_device{}()) {
        assert(n_trees_ > 0 && max_samples_ > 0 && max_depth_ > 0);
        trees_.reserve(n_trees_);
        for (int i = 0; i < n_trees_; ++i) {
            trees_.emplace_back(max_depth_);
        }
    }

    // Insert a new sample; automatically forget oldest if window overflows
    void add_sample(const Sample& s) {
        buffer_.push_back(s);
        if (buffer_.size() > static_cast<size_t>(max_samples_)) {
            buffer_.pop_front();
        }
        rebuild_forest();
    }

    // Predict by majority vote of all trees
    int predict(const std::vector<double>& features) const {
        std::unordered_map<int, int> votes;
        for (const auto& tree : trees_) {
            int pred = tree.predict(features);
            ++votes[pred];
        }
        int best_label = -1;
        int best_cnt = -1;
        for (const auto& kv : votes) {
            if (kv.second > best_cnt) {
                best_cnt = kv.second;
                best_label = kv.first;
            }
        }
        return best_label;
    }

    // Expose current buffer size for testing
    size_t buffer_size() const { return buffer_.size(); }

private:
    int n_trees_;
    int max_samples_;
    int max_depth_;
    std::deque<Sample> buffer_;
    std::vector<DecisionTree> trees_;
    std::mt19937 rng_;

    // Re‑train each tree on a bootstrap sample drawn from the current window
    void rebuild_forest() {
        if (buffer_.empty()) return;
        std::vector<Sample> data(buffer_.begin(), buffer_.end());
        std::uniform_int_distribution<int> idx_dist(0,
            static_cast<int>(data.size()) - 1);
        for (auto& tree : trees_) {
            // Build a bootstrap sample
            std::vector<Sample> bootstrap;
            bootstrap.reserve(data.size());
            for (size_t i = 0; i < data.size(); ++i) {
                bootstrap.push_back(data[idx_dist(rng_)]);
            }
            tree.train(bootstrap, rng_);
        }
    }
};

} // namespace forgetful
