#include <vector>
#include <string>

#include "types.hpp"
#include "core.hpp"
#include <iostream>
#include <cassert>
#include <random>
#include <algorithm>

using namespace spatial;

void test_basic_insert_query() {
    Rect world(0.0, 0.0, 100.0, 100.0);
    LSMTree tree(world, 4, 3);

    tree.insert(Point(10.0, 10.0, "A"));
    tree.insert(Point(20.0, 20.0, "B"));
    tree.insert(Point(30.0, 30.0, "C"));
    tree.insert(Point(40.0, 40.0, "D"));

    Rect query(15.0, 15.0, 35.0, 35.0);
    auto res = tree.rangeQuery(query);
    std::vector<std::string> ids;
    for (const auto& p : res) ids.push_back(p.id);
    std::sort(ids.begin(), ids.end());

    assert(ids.size() == 2);
    assert(ids[0] == "B");
    assert(ids[1] == "C");
}

void test_merge_cascade() {
    Rect world(0.0, 0.0, 1000.0, 1000.0);
    LSMTree tree(world, 2, 4); // small capacities to force merges

    // Insert 20 points; with base capacity 2, we will trigger several merges
    for (int i = 0; i < 20; ++i) {
        double x = i * 10.0;
        double y = i * 5.0;
        tree.insert(Point(x, y, "P" + std::to_string(i)));
    }

    // Query a region that should contain points 5..15
    Rect query(45.0, 22.5, 155.0, 77.5);
    auto res = tree.rangeQuery(query);
    std::vector<std::string> ids;
    for (const auto& p : res) ids.push_back(p.id);
    std::sort(ids.begin(), ids.end());

    // Expected ids: P5 .. P15
    assert(ids.size() == 11);
    for (int i = 5; i <= 15; ++i) {
        assert(std::find(ids.begin(), ids.end(), "P" + std::to_string(i)) != ids.end());
    }
}

void test_boundary_conditions() {
    Rect world(-50.0, -50.0, 50.0, 50.0);
    LSMTree tree(world, 3, 2);

    // Points exactly on the boundary
    tree.insert(Point(-50.0, -50.0, "BL"));
    tree.insert(Point(50.0, 50.0, "TR"));
    tree.insert(Point(-50.0, 50.0, "TL"));
    tree.insert(Point(50.0, -50.0, "BR"));

    Rect query(-50.0, -50.0, 50.0, 50.0);
    auto res = tree.rangeQuery(query);
    assert(res.size() == 4);
    std::vector<std::string> ids;
    for (const auto& p : res) ids.push_back(p.id);
    std::sort(ids.begin(), ids.end());
    assert(ids == std::vector<std::string>({"BL", "BR", "TL", "TR"}));
}

int main() {
    test_basic_insert_query();
    test_merge_cascade();
    test_boundary_conditions();

    std::cout << "All tests passed.\n";
    return 0;
}
