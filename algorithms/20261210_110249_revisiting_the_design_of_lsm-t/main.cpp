#include "types.hpp"

#include <iostream>
#include <cassert>

int main() {
    using namespace lsm;

    // Create an LSM tree with a tiny memtable to force frequent flushes.
    LSMTree tree(2, 2); // memtable_limit = 2, max_runs = 2

    // Basic put/get.
    tree.put(1, "one");
    assert(tree.get(1).has_value() && tree.get(1).value() == "one");

    // Insert a second key to trigger a flush.
    tree.put(2, "two");
    // After flush, both keys should be retrievable.
    assert(tree.get(1).has_value() && tree.get(1).value() == "one");
    assert(tree.get(2).has_value() && tree.get(2).value() == "two");

    // Update an existing key.
    tree.put(1, "ONE");
    assert(tree.get(1).has_value() && tree.get(1).value() == "ONE");

    // Delete a key.
    tree.del(2);
    assert(!tree.get(2).has_value());

    // Delete a non‑existent key (should be a no‑op).
    tree.del(999);
    assert(!tree.get(999).has_value());

    // Force another flush to persist the deletion.
    tree.flush();
    assert(!tree.get(2).has_value());

    // Insert more keys to exceed max_runs and trigger compaction.
    tree.put(3, "three");
    tree.put(4, "four"); // flush #2
    tree.put(5, "five");
    tree.put(6, "six");  // flush #3 -> triggers compaction (max_runs = 2)

    // Verify all live keys are present after compaction.
    assert(tree.get(1).has_value() && tree.get(1).value() == "ONE");
    assert(tree.get(3).has_value() && tree.get(3).value() == "three");
    assert(tree.get(4).has_value() && tree.get(4).value() == "four");
    assert(tree.get(5).has_value() && tree.get(5).value() == "five");
    assert(tree.get(6).has_value() && tree.get(6).value() == "six");
    assert(!tree.get(2).has_value()); // still deleted

    // Edge case: overwrite a key after it has been deleted.
    tree.put(2, "TWO");
    assert(tree.get(2).has_value() && tree.get(2).value() == "TWO");

    // Clean up: ensure no memory leaks or dangling resources (valgrind would confirm).
    std::cout << "All LSMTree unit tests passed.\n";
    return 0;
}
