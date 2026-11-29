#include <algorithm>

#include "core.hpp"
#include <iostream>
#include <vector>
#include <cassert>
#include <cmath>

using namespace kdtree;

int main() {
    // Helper lambda to compare points
    auto equalPoints = [](const std::vector<double>& a, const std::vector<double>& b) {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i) {
            if (std::abs(a[i] - b[i]) > 1e-9) return false;
        }
        return true;
    };

    // Test 1: Empty tree
    {
        std::vector<std::vector<double>> pts;
        KDTree tree = buildKDTree(pts);
        assert(tree.root == nullptr);
    }

    // Test 2: Single point
    {
        std::vector<std::vector<double>> pts = {{1.0, 2.0, 3.0}};
        KDTree tree = buildKDTree(pts);
        assert(tree.root != nullptr);
        std::vector<double> query = {1.0, 2.0, 3.0};
        std::vector<double> nn = nearestNeighbor(tree, query);
        assert(equalPoints(nn, query));
    }

    // Test 3: Multiple points, 2D
    {
        std::vector<std::vector<double>> pts = {
            {2.0, 3.0},
            {5.0, 4.0},
            {9.0, 6.0},
            {4.0, 7.0},
            {8.0, 1.0},
            {7.0, 2.0}
        };
        KDTree tree = buildKDTree(pts);
        std::vector<double> query = {9.0, 2.0};
        std::vector<double> nn = nearestNeighbor(tree, query);
        // Expected nearest is {8.0, 1.0}
        assert(equalPoints(nn, {8.0, 1.0}));
    }

    // Test 4: Duplicate points
    {
        std::vector<std::vector<double>> pts = {
            {1.0, 1.0},
            {1.0, 1.0},
            {2.0, 2.0}
        };
        KDTree tree = buildKDTree(pts);
        std::vector<double> query = {1.0, 1.0};
        std::vector<double> nn = nearestNeighbor(tree, query);
        assert(equalPoints(nn, {1.0, 1.0}));
    }

    // Test 5: Query far away
    {
        std::vector<std::vector<double>> pts = {
            {0.0, 0.0},
            {10.0, 10.0}
        };
        KDTree tree = buildKDTree(pts);
        std::vector<double> query = {100.0, 100.0};
        std::vector<double> nn = nearestNeighbor(tree, query);
        assert(equalPoints(nn, {10.0, 10.0}));
    }

    // Test 6: High dimensional data (5D)
    {
        std::vector<std::vector<double>> pts = {
            {1, 2, 3, 4, 5},
            {5, 4, 3, 2, 1},
            {2, 3, 4, 5, 6}
        };
        KDTree tree = buildKDTree(pts);
        std::vector<double> query = {3, 3, 3, 3, 3};
        std::vector<double> nn = nearestNeighbor(tree, query);
        // Compute distances manually
        double d1 = distanceSquared(pts[0], query);
        double d2 = distanceSquared(pts[1], query);
        double d3 = distanceSquared(pts[2], query);
        double minDist = std::min({d1, d2, d3});
        if (minDist == d1) assert(equalPoints(nn, pts[0]));
        else if (minDist == d2) assert(equalPoints(nn, pts[1]));
        else assert(equalPoints(nn, pts[2]));
    }

    std::cout << "All tests passed successfully." << std::endl;
    return 0;
}
