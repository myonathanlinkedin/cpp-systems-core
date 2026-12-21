#include <vector>
#include <algorithm>

#include "types.hpp"
#include "core.hpp"
#include <iostream>
#include <set>
#include <random>
#include <cassert>

void test_basic() {
    LSMHBTree db(4, 2);
    db.insert(5);
    db.insert(1);
    db.insert(3);
    db.insert(7);
    db.insert(2);
    db.insert(6);
    auto res = db.rangeQuery(2, 5);
    std::vector<int> expected = {2, 3, 5};
    assert(res == expected);
}

void test_random() {
    const int N = 1000;
    LSMHBTree db(16, 4);
    std::vector<int> data;
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(0, 10000);
    for (int i = 0; i < N; ++i) {
        int v = dist(rng);
        data.push_back(v);
        db.insert(v);
    }
    std::sort(data.begin(), data.end());
    data.erase(std::unique(data.begin(), data.end()), data.end());
    for (int i = 0; i < 100; ++i) {
        int lo = dist(rng);
        int hi = dist(rng);
        if (lo > hi) std::swap(lo, hi);
        auto got = db.rangeQuery(lo, hi);
        std::vector<int> expect;
        for (int v : data) if (v >= lo && v <= hi) expect.push_back(v);
        assert(got == expect);
    }
}

int main() {
    test_basic();
    test_random();
    std::cout << "All tests passed.\n";
    return 0;
}
