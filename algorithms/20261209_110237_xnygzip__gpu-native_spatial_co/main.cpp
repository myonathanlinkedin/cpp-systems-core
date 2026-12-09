#include <vector>

#include "types.hpp"
#include "core.hpp"
#include <iostream>
#include <cassert>
#include <random>
#include <algorithm>

using namespace pccompress;

void test_empty() {
    std::vector<Point3D> pts;
    auto buf = compress(pts, 0.01f);
    assert(buf.empty());
    auto dec = decompress(buf);
    assert(dec.empty());
}

void test_single_point() {
    std::vector<Point3D> pts = { {1.0f, 2.0f, 3.0f} };
    auto buf = compress(pts, 0.001f);
    assert(!buf.empty());
    auto dec = decompress(buf);
    assert(dec.size() == 1);
    assert(distance(pts[0], dec[0]) <= 0.001f);
}

void test_large_epsilon() {
    // Points spread but epsilon large enough to merge all.
    std::vector<Point3D> pts = { {0,0,0}, {10,10,10}, {5,5,5} };
    auto buf = compress(pts, 20.0f);
    auto dec = decompress(buf);
    // All points collapsed to one centroid.
    assert(dec.size() == pts.size());
    for (size_t i = 0; i < pts.size(); ++i) {
        assert(distance(pts[i], dec[i]) <= 20.0f);
    }
    // All decompressed points should be identical.
    for (size_t i = 1; i < dec.size(); ++i) {
        assert(dec[i].x == dec[0].x && dec[i].y == dec[0].y && dec[i].z == dec[0].z);
    }
}

void test_small_epsilon() {
    // Random points within a unit cube.
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    std::vector<Point3D> pts;
    for (int i = 0; i < 100; ++i) {
        pts.emplace_back(dist(rng), dist(rng), dist(rng));
    }
    float eps = 0.01f; // small, should keep many leaves
    auto buf = compress(pts, eps);
    auto dec = decompress(buf);
    assert(dec.size() == pts.size());
    for (size_t i = 0; i < pts.size(); ++i) {
        assert(distance(pts[i], dec[i]) <= eps);
    }
}

int main() {
    test_empty();
    test_single_point();
    test_large_epsilon();
    test_small_epsilon();
    std::cout << "All tests passed.\n";
    return 0;
}
