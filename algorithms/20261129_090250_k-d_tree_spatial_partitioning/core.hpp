#include <vector>

#pragma once
#include "types.hpp"

namespace kdtree {

// Build a KDTree from a set of points
KDTree buildKDTree(const std::vector<std::vector<double>>& points, std::size_t depth = 0);

// Compute squared Euclidean distance between two points
double distanceSquared(const std::vector<double>& a, const std::vector<double>& b);

// Find the nearest neighbor to target in the KDTree
std::vector<double> nearestNeighbor(const KDTree& tree, const std::vector<double>& target);

} // namespace kdtree
