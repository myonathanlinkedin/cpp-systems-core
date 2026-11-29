#include <vector>
#include <memory>
#include <numeric>

#include "core.hpp"
#include <algorithm>
#include <limits>
#include <cmath>
#include <cassert>

namespace kdtree {

// Helper function to build tree recursively
static std::unique_ptr<KDNode> buildRecursive(std::vector<std::vector<double>>& pts,
                                             std::size_t depth,
                                             std::size_t dim) {
    if (pts.empty()) return nullptr;

    std::size_t axis = depth % dim;
    std::size_t medianIdx = pts.size() / 2;

    // nth_element to find median on current axis
    std::nth_element(pts.begin(), pts.begin() + medianIdx, pts.end(),
        [axis](const std::vector<double>& a, const std::vector<double>& b) {
            return a[axis] < b[axis];
        });

    std::vector<double> medianPoint = pts[medianIdx];
    std::vector<std::vector<double>> leftPts(pts.begin(), pts.begin() + medianIdx);
    std::vector<std::vector<double>> rightPts(pts.begin() + medianIdx + 1, pts.end());

    auto node = std::make_unique<KDNode>(medianPoint);
    node->left = buildRecursive(leftPts, depth + 1, dim);
    node->right = buildRecursive(rightPts, depth + 1, dim);
    return node;
}

KDTree buildKDTree(const std::vector<std::vector<double>>& points, std::size_t depth) {
    KDTree tree(0);
    if (points.empty()) return tree;

    // Ensure all points have same dimension
    std::size_t dim = points[0].size();
    for (const auto& pt : points) {
        assert(pt.size() == dim && "All points must have the same dimension");
    }
    tree.dimension = dim;

    // Copy points to allow modification
    std::vector<std::vector<double>> ptsCopy = points;
    tree.root = buildRecursive(ptsCopy, depth, dim);
    return tree;
}

double distanceSquared(const std::vector<double>& a, const std::vector<double>& b) {
    assert(a.size() == b.size() && "Dimension mismatch in distance calculation");
    double dist = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        double diff = a[i] - b[i];
        dist += diff * diff;
    }
    return dist;
}

// Recursive helper for nearest neighbor search
static void nearestRecursive(const KDNode* node,
                             const std::vector<double>& target,
                             std::size_t depth,
                             std::size_t dim,
                             std::vector<double>& bestPoint,
                             double& bestDist) {
    if (!node) return;

    double d = distanceSquared(node->point, target);
    if (d < bestDist) {
        bestDist = d;
        bestPoint = node->point;
    }

    std::size_t axis = depth % dim;
    const KDNode* next = nullptr;
    const KDNode* other = nullptr;

    if (target[axis] < node->point[axis]) {
        next = node->left.get();
        other = node->right.get();
    } else {
        next = node->right.get();
        other = node->left.get();
    }

    nearestRecursive(next, target, depth + 1, dim, bestPoint, bestDist);

    double diff = target[axis] - node->point[axis];
    double diffSq = diff * diff;
    if (diffSq < bestDist) {
        nearestRecursive(other, target, depth + 1, dim, bestPoint, bestDist);
    }
}

std::vector<double> nearestNeighbor(const KDTree& tree, const std::vector<double>& target) {
    assert(tree.root && "KDTree is empty");
    assert(target.size() == tree.dimension && "Target dimension mismatch");
    std::vector<double> bestPoint;
    double bestDist = std::numeric_limits<double>::infinity();
    nearestRecursive(tree.root.get(), target, 0, tree.dimension, bestPoint, bestDist);
    return bestPoint;
}

} // namespace kdtree
