#include <utility>

#include <iostream>
#include <vector>
#include <string>
#include <cassert>
#include "types.hpp"
#include "core.hpp"

int main() {
    SkipList<int, std::string> sl;

    // Test insertion and find
    sl.insert(10, "ten");
    sl.insert(20, "twenty");
    sl.insert(30, "thirty");
    std::string val;
    assert(sl.find(10, val) && val == "ten");
    assert(sl.find(20, val) && val == "twenty");
    assert(sl.find(30, val) && val == "thirty");
    assert(!sl.find(40, val));

    // Test duplicate key replacement
    sl.insert(20, "TWENTY");
    assert(sl.find(20, val) && val == "TWENTY");

    // Test deletion
    assert(sl.erase(20));
    assert(!sl.find(20, val));
    assert(!sl.erase(20)); // already deleted

    // Test range query
    sl.insert(5, "five");
    sl.insert(15, "fifteen");
    sl.insert(25, "twenty-five");
    auto range = sl.range(10, 25);
    std::vector<std::pair<int, std::string>> expected = {
        {10, "ten"},
        {15, "fifteen"},
        {25, "twenty-five"}
    };
    assert(range == expected);

    // Test empty range
    auto emptyRange = sl.range(100, 200);
    assert(emptyRange.empty());

    // Test large number of insertions
    SkipList<int, std::string> largeSl;
    const int N = 1000;
    for (int i = 0; i < N; ++i) {
        largeSl.insert(i, "num" + std::to_string(i));
    }
    for (int i = 0; i < N; ++i) {
        std::string v;
        assert(largeSl.find(i, v) && v == "num" + std::to_string(i));
    }

    // Test range on large list
    auto largeRange = largeSl.range(500, 510);
    assert(largeRange.size() == 11);
    for (int i = 0; i <= 10; ++i) {
        assert(largeRange[i].first == 500 + i);
        assert(largeRange[i].second == "num" + std::to_string(500 + i));
    }

    std::cout << "All tests passed successfully." << std::endl;
    return 0;
}
