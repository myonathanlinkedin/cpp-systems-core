#include <vector>
#include <memory>
#include <algorithm>

#include "core.hpp"
#include <climits>
#include <queue>
#include <cassert>

struct BTree::Node {
    bool leaf;
    std::vector<int> keys;
    std::vector<std::shared_ptr<Node>> children;
    explicit Node(bool leaf_) : leaf(leaf_) {};
};

BTree::BTree(int t_) : t(t_) {
    root = std::make_shared<Node>(true);
}

void BTree::insert(int key) {
    if (root->keys.size() == 2 * t - 1) {
        auto s = std::make_shared<Node>(false);
        s->children.push_back(root);
        splitChild(s, 0);
        root = s;
    }
    insertNonFull(root, key);
}

void BTree::insertNonFull(std::shared_ptr<Node> node, int key) {
    int i = static_cast<int>(node->keys.size()) - 1;
    if (node->leaf) {
        node->keys.push_back(0);
        while (i >= 0 && key < node->keys[i]) {
            node->keys[i + 1] = node->keys[i];
            --i;
        }
        node->keys[i + 1] = key;
    } else {
        while (i >= 0 && key < node->keys[i]) --i;
        ++i;
        if (node->children[i]->keys.size() == 2 * t - 1) {
            splitChild(node, i);
            if (key > node->keys[i]) ++i;
        }
        insertNonFull(node->children[i], key);
    }
}

void BTree::splitChild(std::shared_ptr<Node> parent, int idx) {
    auto y = parent->children[idx];
    int median = y->keys[t - 1];
    auto z = std::make_shared<Node>(y->leaf);
    for (int j = 0; j < t - 1; ++j) z->keys.push_back(y->keys[t + j]);
    y->keys.resize(t - 1);
    if (!y->leaf) {
        for (int j = 0; j < t; ++j) z->children.push_back(y->children[t + j]);
        y->children.resize(t);
    }
    parent->children.insert(parent->children.begin() + idx + 1, z);
    parent->keys.insert(parent->keys.begin() + idx, median);
}

void BTree::rangeQueryNode(const std::shared_ptr<Node>& node, int lo, int hi, std::vector<int>& out) const {
    size_t i = 0;
    while (i < node->keys.size() && node->keys[i] < lo) ++i;
    for (; i < node->keys.size() && node->keys[i] <= hi; ++i) {
        if (!node->leaf) rangeQueryNode(node->children[i], lo, hi, out);
        out.push_back(node->keys[i]);
    }
    if (!node->leaf) rangeQueryNode(node->children[i], lo, hi, out);
}

std::vector<int> BTree::rangeQuery(int lo, int hi) const {
    std::vector<int> res;
    if (root) rangeQueryNode(root, lo, hi, res);
    std::sort(res.begin(), res.end());
    return res;
}

// LSMHBTree
LSMHBTree::LSMHBTree(size_t memThresh, size_t runThresh)
    : memThreshold(memThresh), runThreshold(runThresh) {}

void LSMHBTree::insert(int key) {
    memtable.push_back(key);
    if (memtable.size() >= memThreshold) flushMemtable();
}

void LSMHBTree::flushMemtable() {
    if (memtable.empty()) return;
    std::sort(memtable.begin(), memtable.end());
    auto tree = std::make_shared<BTree>(2);
    for (int k : memtable) tree->insert(k);
    runs.push_back(tree);
    memtable.clear();
    maybeMergeRuns();
}

void LSMHBTree::maybeMergeRuns() {
    while (runs.size() > runThreshold) {
        auto a = runs[0];
        auto b = runs[1];
        auto ra = a->rangeQuery(INT_MIN, INT_MAX);
        auto rb = b->rangeQuery(INT_MIN, INT_MAX);
        std::vector<int> merged;
        merged.reserve(ra.size() + rb.size());
        std::merge(ra.begin(), ra.end(), rb.begin(), rb.end(), std::back_inserter(merged));
        merged.erase(std::unique(merged.begin(), merged.end()), merged.end());
        auto mergedTree = std::make_shared<BTree>(2);
        for (int k : merged) mergedTree->insert(k);
        runs.erase(runs.begin(), runs.begin() + 2);
        runs.insert(runs.begin(), mergedTree);
    }
}

std::vector<int> LSMHBTree::rangeQuery(int lo, int hi) const {
    std::vector<int> result;
    for (int k : memtable) if (k >= lo && k <= hi) result.push_back(k);
    for (const auto& tree : runs) {
        auto part = tree->rangeQuery(lo, hi);
        result.insert(result.end(), part.begin(), part.end());
    }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}
