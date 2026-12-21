#pragma once
#include <vector>
#include <memory>
#include <algorithm>

class BTree {
public:
    explicit BTree(int t = 2);
    void insert(int key);
    std::vector<int> rangeQuery(int lo, int hi) const;
private:
    struct Node;
    std::shared_ptr<Node> root;
    int t;
    void insertNonFull(std::shared_ptr<Node> node, int key);
    void splitChild(std::shared_ptr<Node> parent, int idx);
    void rangeQueryNode(const std::shared_ptr<Node>& node, int lo, int hi, std::vector<int>& out) const;
};

class LSMHBTree {
public:
    explicit LSMHBTree(size_t memThreshold = 8, size_t runThreshold = 4);
    void insert(int key);
    std::vector<int> rangeQuery(int lo, int hi) const;
private:
    size_t memThreshold;
    size_t runThreshold;
    std::vector<int> memtable;
    std::vector<std::shared_ptr<BTree>> runs;
    void flushMemtable();
    void maybeMergeRuns();
};
