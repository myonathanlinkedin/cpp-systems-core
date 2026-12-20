#include <vector>
#include <memory>

#include "core.hpp"
#include <algorithm>

namespace spatial {

// ---------- Quadtree Implementation ----------
Quadtree::Quadtree(const Rect& bounds, std::size_t nodeCapacity)
    : root_(std::make_unique<Node>(bounds, nodeCapacity)) {}

bool Quadtree::insert(const Point& p) {
    if (!root_->bounds.contains(p)) return false;
    insert(root_.get(), p);
    return true;
}

void Quadtree::insert(Node* node, const Point& p) {
    if (!node->bounds.contains(p)) return;

    if (node->isLeaf()) {
        if (node->points.size() < node->capacity) {
            node->points.push_back(p);
            return;
        }
        subdivide(node);
        // Reinsert existing points
        std::vector<Point> oldPoints = std::move(node->points);
        node->points.clear();
        for (const auto& pt : oldPoints) insert(node, pt);
    }
    // Insert into appropriate child
    for (auto& child : node->children) insert(child.get(), p);
}

void Quadtree::subdivide(Node* node) {
    const Rect& b = node->bounds;
    double midX = (b.minX + b.maxX) / 2.0;
    double midY = (b.minY + b.maxY) / 2.0;

    // NW
    node->children[0] = std::make_unique<Node>(Rect(b.minX, midY, midX, b.maxY), node->capacity);
    // NE
    node->children[1] = std::make_unique<Node>(Rect(midX, midY, b.maxX, b.maxY), node->capacity);
    // SW
    node->children[2] = std::make_unique<Node>(Rect(b.minX, b.minY, midX, midY), node->capacity);
    // SE
    node->children[3] = std::make_unique<Node>(Rect(midX, b.minY, b.maxX, midY), node->capacity);
}

void Quadtree::query(const Rect& range, std::vector<Point>& out) const {
    query(root_.get(), range, out);
}

void Quadtree::query(const Node* node, const Rect& range, std::vector<Point>& out) const {
    if (!node->bounds.intersects(range)) return;

    if (node->isLeaf()) {
        for (const auto& p : node->points) {
            if (range.contains(p)) out.push_back(p);
        }
        return;
    }
    for (const auto& child : node->children) query(child.get(), range, out);
}

void Quadtree::collectAll(std::vector<Point>& out) const {
    collectAll(root_.get(), out);
}

void Quadtree::collectAll(const Node* node, std::vector<Point>& out) const {
    if (!node) return;
    if (node->isLeaf()) {
        out.insert(out.end(), node->points.begin(), node->points.end());
        return;
    }
    for (const auto& child : node->children) collectAll(child.get(), out);
}

void Quadtree::clear() {
    root_ = std::make_unique<Node>(root_->bounds, root_->capacity);
}

// ---------- LSMTree Implementation ----------
LSMTree::LSMTree(const Rect& globalBounds, std::size_t baseCapacity, std::size_t maxLevels)
    : globalBounds_(globalBounds) {
    std::size_t cap = baseCapacity;
    for (std::size_t i = 0; i < maxLevels; ++i) {
        levels_.emplace_back(globalBounds_, cap);
        cap *= 2; // exponential growth per level
    }
}

void LSMTree::insert(const Point& p) {
    // Insert into level 0
    if (!levels_[0].tree->insert(p)) return; // out of global bounds
    ++levels_[0].count;
    // Cascade merges if needed
    for (std::size_t i = 0; i < levels_.size(); ++i) {
        if (levels_[i].count > levels_[i].capacity) {
            mergeLevel(i);
        } else {
            break;
        }
    }
}

void LSMTree::mergeLevel(std::size_t idx) {
    if (idx + 1 >= levels_.size()) {
        // No higher level; simply clear current level (data would be lost in a real LSM)
        levels_[idx].tree->clear();
        levels_[idx].count = 0;
        return;
    }

    // Extract all points from current level
    std::vector<Point> buffer;
    levels_[idx].tree->collectAll(buffer);
    // Clear current level
    levels_[idx].tree->clear();
    levels_[idx].count = 0;

    // Insert into next level
    for (const auto& pt : buffer) {
        levels_[idx + 1].tree->insert(pt);
        ++levels_[idx + 1].count;
    }
    // If next level overflows, recursion will handle it in the caller loop
}

std::vector<Point> LSMTree::rangeQuery(const Rect& range) const {
    std::vector<Point> result;
    for (const auto& lvl : levels_) {
        std::vector<Point> partial;
        lvl.tree->query(range, partial);
        result.insert(result.end(), partial.begin(), partial.end());
    }
    return result;
}

} // namespace spatial
