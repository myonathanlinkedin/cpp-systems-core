#include <iostream>
#include <cassert>
#include "core.cpp"

void test_basic_insert_and_query() {
    SpatialLSMTree tree(4); // low threshold to force compaction quickly
    tree.insert(Point(0.1, 0.2, "A"));
    tree.insert(Point(0.4, 0.5, "B"));
    tree.insert(Point(0.9, 0.9, "C"));
    tree.insert(Point(0.15, 0.25, "D"));
    // Query a region that contains A and D
    auto res = tree.rangeQuery(0.0, 0.2, 0.0, 0.3);
    assert(res.size() == 2);
    bool hasA = false, hasD = false;
    for (const auto& p : res) {
        if (p.id == "A") hasA = true;
        if (p.id == "D") hasD = true;
    }
    assert(hasA && hasD);
}

void test_compaction_and_query_consistency() {
    SpatialLSMTree tree(3);
    // Insert 10 points uniformly distributed
    for (int i = 0; i < 10; ++i) {
        double x = static_cast<double>(i) / 10.0;
        double y = static_cast<double>(9 - i) / 10.0;
        tree.insert(Point(x, y, "P" + std::to_string(i)));
    }
    // After many inserts, tree should have compacted to several levels
    // Query whole space should return all points
    auto all = tree.rangeQuery(0.0, 1.0, 0.0, 1.0);
    assert(all.size() == 10);
    // Verify each id is present
    for (int i = 0; i < 10; ++i) {
        bool found = false;
        for (const auto& p : all) {
            if (p.id == "P" + std::to_string(i)) {
                found = true;
                break;
            }
        }
        assert(found);
    }
}

void test_edge_cases() {
    SpatialLSMTree tree(5);
    // Points on the border of quadrants
    tree.insert(Point(0.5, 0.5, "Center"));
    tree.insert(Point(0.0, 0.0, "Origin"));
    tree.insert(Point(1.0, 1.0, "Corner")); // Assuming coordinates may be exactly 1.0
    // Query that includes borders
    auto res = tree.rangeQuery(0.0, 1.0, 0.0, 1.0);
    assert(res.size() == 3);
    // Query a sub‑region that excludes Corner
    auto sub = tree.rangeQuery(0.0, 0.9, 0.0, 0.9);
    assert(sub.size() == 2);
    bool hasCorner = false;
    for (const auto& p : sub) {
        if (p.id == "Corner") hasCorner = true;
    }
    assert(!hasCorner);
}

int main() {
    test_basic_insert_and_query();
    test_compaction_and_query_consistency();
    test_edge_cases();
    std::cout << "All SpatialLSMTree tests passed.\n";
    return 0;
}
