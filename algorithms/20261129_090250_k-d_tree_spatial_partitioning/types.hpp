#pragma once
#include <vector>
#include <memory>

namespace kdtree {

// Forward declaration of KDNode for use in KDTree
struct KDNode;

// KDTree node structure
struct KDNode {
    std::vector<double> point;
    std::unique_ptr<KDNode> left;
    std::unique_ptr<KDNode> right;

    explicit KDNode(const std::vector<double>& pt)
        : point(pt), left(nullptr), right(nullptr) {};
};

// KDTree container
struct KDTree {
    std::unique_ptr<KDNode> root;
    std::size_t dimension;

    explicit KDTree(std::size_t dim)
        : root(nullptr), dimension(dim) {};
};

} // namespace kdtree
