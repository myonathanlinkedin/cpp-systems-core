#include <iostream>
#include <vector>
#include <cassert>
#include "types.hpp"
#include "core.hpp"

int main() {
    // Helper lambda to create operations
    auto inv = [](int tid, Method m, int val, int oid) {
        return Operation{tid, OpKind::Invoke, m, val, oid};
    };
    auto resp = [](int tid, Method m, int val, int oid) {
        return Operation{tid, OpKind::Response, m, val, oid};
    };

    // Test 1: Linearizable history (simple stack)
    // Thread 0: push 1
    // Thread 1: push 2
    // Thread 0: pop -> 2
    // Thread 1: pop -> 1
    std::vector<Operation> hist1 = {
        inv(0, Method::Push, 1, 0), resp(0, Method::Push, 0, 0),
        inv(1, Method::Push, 2, 1), resp(1, Method::Push, 0, 1),
        inv(0, Method::Pop, 0, 2), resp(0, Method::Pop, 2, 2),
        inv(1, Method::Pop, 0, 3), resp(1, Method::Pop, 1, 3)
    };
    assert(isLinearizable(hist1) && "Test 1 should be linearizable");

    // Test 2: Linearizable with overlapping operations
    // Thread 0: push 10
    // Thread 1: pop -> 10 (overlaps)
    std::vector<Operation> hist2 = {
        inv(0, Method::Push, 10, 0), inv(1, Method::Pop, 0, 1),
        resp(0, Method::Push, 0, 0), resp(1, Method::Pop, 10, 1)
    };
    assert(isLinearizable(hist2) && "Test 2 should be linearizable");

    // Test 3: Non‑linearizable history (two pops returning same value)
    // Stack contains a single element 5, but both pops claim to return 5
    std::vector<Operation> hist3 = {
        inv(0, Method::Push, 5, 0), resp(0, Method::Push, 0, 0),
        inv(1, Method::Pop, 0, 1), resp(1, Method::Pop, 5, 1),
        inv(2, Method::Pop, 0, 2), resp(2, Method::Pop, 5, 2)
    };
    assert(!isLinearizable(hist3) && "Test 3 must be non‑linearizable");

    // Test 4: Empty pop on empty stack (allowed, returns -1)
    std::vector<Operation> hist4 = {
        inv(0, Method::Pop, 0, 0), resp(0, Method::Pop, -1, 0)
    };
    assert(isLinearizable(hist4) && "Test 4 should be linearizable");

    // Test 5: Complex interleaving
    // Thread 0: push 1
    // Thread 1: push 2
    // Thread 0: pop -> 2
    // Thread 2: push 3
    // Thread 1: pop -> 1
    // Thread 2: pop -> 3
    std::vector<Operation> hist5 = {
        inv(0, Method::Push, 1, 0), resp(0, Method::Push, 0, 0),
        inv(1, Method::Push, 2, 1), resp(1, Method::Push, 0, 1),
        inv(0, Method::Pop, 0, 2), resp(0, Method::Pop, 2, 2),
        inv(2, Method::Push, 3, 3), resp(2, Method::Push, 0, 3),
        inv(1, Method::Pop, 0, 4), resp(1, Method::Pop, 1, 4),
        inv(2, Method::Pop, 0, 5), resp(2, Method::Pop, 3, 5)
    };
    assert(isLinearizable(hist5) && "Test 5 should be linearizable");

    std::cout << "All linearizability tests passed.\n";
    return 0;
}
