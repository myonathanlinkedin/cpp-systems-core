#pragma once

#include <vector>
#include <algorithm>
#include <memory>
#include <cassert>

namespace btree {

struct BTreeNode {
    // Minimum degree (defines the range for number of keys)
    int t;
    // Current number of keys
    int n;
    // True when node is leaf. Otherwise false
    bool leaf;
    // Keys stored in node (sorted)
    std::vector<int> keys;
    // Child pointers
    std::vector<BTreeNode*> children;

    // Default constructor required for containers
    BTreeNode() = default;

    // Parameterized constructor
    BTreeNode(int _t, bool _leaf);

    // Destructor to recursively delete children
    ~BTreeNode();

    // Search key in subtree rooted with this node
    BTreeNode* search(int k) const;

    // Insert a new key in subtree rooted with this node.
    // Assumes node is non-full when called.
    void insertNonFull(int k);

    // Split the child y of this node. i is index of y in child array.
    void splitChild(int i, BTreeNode* y);

    // Utility to traverse node and collect keys in-order
    void traverse(std::vector<int>& out) const;
};

class BTree {
public:
    // Minimum degree
    explicit BTree(int _t);
    ~BTree();

    // Search key in the tree
    bool search(int k) const;

    // Insert a new key
    void insert(int k);

    // Return all keys in sorted order (in-order traversal)
    std::vector<int> keysInOrder() const;

private:
    BTreeNode* root;
    int t; // Minimum degree

    // Disallow copy semantics
    BTree(const BTree&) = delete;
    BTree& operator=(const BTree&) = delete;
};

} // namespace btree
