#include <vector>
#include <cassert>

#include "types.hpp"
#include <iostream>

namespace btree {

// ---------- BTreeNode implementation ----------
BTreeNode::BTreeNode(int _t, bool _leaf)
    : t(_t), n(0), leaf(_leaf), keys(_t * 2 - 1), children(_t * 2, nullptr) {
    // keys vector sized to maximum possible keys (2t-1)
    // children vector sized to maximum possible children (2t)
}

BTreeNode::~BTreeNode() {
    for (BTreeNode* child : children) {
        delete child;
    }
}

BTreeNode* BTreeNode::search(int k) const {
    // Find the first key greater than or equal to k
    int i = 0;
    while (i < n && k > keys[i]) {
        ++i;
    }

    // If the found key is equal to k, return this node
    if (i < n && keys[i] == k) {
        return const_cast<BTreeNode*>(this);
    }

    // If this is a leaf node, key is not present
    if (leaf) {
        return nullptr;
    }

    // Recur on the appropriate child
    assert(i < static_cast<int>(children.size()));
    return children[i]->search(k);
}

void BTreeNode::splitChild(int i, BTreeNode* y) {
    // y is full (has 2t-1 keys). Split it into y and z.
    BTreeNode* z = new BTreeNode(y->t, y->leaf);
    z->n = t - 1; // New node will have t-1 keys

    // Copy the last (t-1) keys of y to z
    for (int j = 0; j < t - 1; ++j) {
        z->keys[j] = y->keys[j + t];
    }

    // If y is not leaf, copy the last t children of y to z
    if (!y->leaf) {
        for (int j = 0; j < t; ++j) {
            z->children[j] = y->children[j + t];
        }
    }

    y->n = t - 1; // Reduce number of keys in y

    // Insert a new child into this node
    children.insert(children.begin() + i + 1, z);
    // Move keys to make space for middle key of y
    keys.insert(keys.begin() + i, y->keys[t - 1]);

    ++n;
}

void BTreeNode::insertNonFull(int k) {
    int i = n - 1;

    if (leaf) {
        // Insert the new key into the correct position
        while (i >= 0 && keys[i] > k) {
            keys[i + 1] = keys[i];
            --i;
        }
        keys[i + 1] = k;
        ++n;
    } else {
        // Find the child which is going to have the new key
        while (i >= 0 && keys[i] > k) {
            --i;
        }
        ++i; // Child index to descend

        // If the found child is full, split it
        if (children[i]->n == 2 * t - 1) {
            splitChild(i, children[i]);
            // After split, the middle key of children[i] moves up and
            // children[i] is split into two. Decide which of the two
            // will have the new key.
            if (keys[i] < k) {
                ++i;
            }
        }
        children[i]->insertNonFull(k);
    }
}

void BTreeNode::traverse(std::vector<int>& out) const {
    int i = 0;
    for (; i < n; ++i) {
        if (!leaf) {
            children[i]->traverse(out);
        }
        out.push_back(keys[i]);
    }
    if (!leaf) {
        children[i]->traverse(out);
    }
}

// ---------- BTree implementation ----------
BTree::BTree(int _t) : root(nullptr), t(_t) {
    assert(t >= 2); // Minimum degree must be at least 2
}

BTree::~BTree() {
    delete root;
}

bool BTree::search(int k) const {
    if (!root) return false;
    return root->search(k) != nullptr;
}

void BTree::insert(int k) {
    // If tree is empty, allocate root
    if (!root) {
        root = new BTreeNode(t, true);
        root->keys[0] = k;
        root->n = 1;
        return;
    }

    // If root is full, tree grows in height
    if (root->n == 2 * t - 1) {
        BTreeNode* s = new BTreeNode(t, false);
        s->children[0] = root;
        s->splitChild(0, root);
        // Determine which child will have new key
        int i = (s->keys[0] < k) ? 1 : 0;
        s->children[i]->insertNonFull(k);
        root = s;
    } else {
        root->insertNonFull(k);
    }
}

std::vector<int> BTree::keysInOrder() const {
    std::vector<int> out;
    if (root) {
        root->traverse(out);
    }
    return out;
}

} // namespace btree
