#include <vector>

#include "types.hpp"
#include <iostream>
#include <random>
#include <set>
#include <algorithm>
#include <cassert>

int main() {
    using namespace btree;

    // Test 1: Basic insertion and search
    {
        BTree tree(3); // Minimum degree t = 3
        std::vector<int> data = {10, 20, 5, 6, 12, 30, 7, 17};

        for (int v : data) {
            tree.insert(v);
        }

        // Verify all inserted keys are searchable
        for (int v : data) {
            assert(tree.search(v) && "Inserted key should be found");
        }

        // Verify a non‑existent key is not found
        assert(!tree.search(999) && "Non‑existent key must not be found");
    }

    // Test 2: In‑order traversal yields sorted sequence without duplicates
    {
        BTree tree(4);
        std::set<int> unique_vals;
        std::mt19937 rng(42);
        std::uniform_int_distribution<int> dist(0, 1000);

        // Insert 200 random values (allow duplicates, B‑Tree will store duplicates)
        for (int i = 0; i < 200; ++i) {
            int v = dist(rng);
            tree.insert(v);
            unique_vals.insert(v);
        }

        std::vector<int> traversed = tree.keysInOrder();
        // The B‑Tree implementation stores each inserted value, even duplicates.
        // Therefore, the size of traversed must equal number of insertions.
        assert(traversed.size() == 200);

        // Verify that the traversed vector is non‑decreasing
        for (size_t i = 1; i < traversed.size(); ++i) {
            assert(traversed[i - 1] <= traversed[i] && "Traversal must be sorted");
        }

        // Spot‑check a few random keys for presence
        for (int i = 0; i < 10; ++i) {
            int key = *std::next(unique_vals.begin(), i * 5);
            assert(tree.search(key) && "Key from set must be found");
        }
    }

    // Test 3: Stress test with sequential inserts (edge case for split propagation)
    {
        const int degree = 2;
        BTree tree(degree);
        const int N = 1000;
        for (int i = 1; i <= N; ++i) {
            tree.insert(i);
        }

        // All keys 1..N must be searchable
        for (int i = 1; i <= N; ++i) {
            assert(tree.search(i) && "Sequential key must be found");
        }

        // Verify traversal yields exactly 1..N
        std::vector<int> traversed = tree.keysInOrder();
        assert(traversed.size() == static_cast<size_t>(N));
        for (int i = 0; i < N; ++i) {
            assert(traversed[i] == i + 1 && "Traversal must match sequential order");
        }
    }

    std::cout << "All B‑Tree unit tests passed successfully.\n";
    return 0;
}
