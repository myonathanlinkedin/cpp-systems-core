#pragma once

#include "types.hpp"
#include <memory>
#include <vector>

namespace spatial {

class Quadtree {
public:
    explicit Quadtree(const Rect& bounds, std::size_t nodeCapacity = 4);
    bool insert(const Point& p);
    void query(const Rect& range, std::vector<Point>& out) const;
    void collectAll(std::vector<Point>& out) const;
    void clear();

private:
    struct Node {
        Rect bounds;
        std::size_t capacity;
        std::vector<Point> points;
        std::unique_ptr<Node> children[4];
        bool isLeaf() const { return children[0] == nullptr; };

        Node(const Rect& b, std::size_t cap) : bounds(b), capacity(cap) {}
    };

    std::unique_ptr<Node> root_;
    void insert(Node* node, const Point& p);
    void query(const Node* node, const Rect& range, std::vector<Point>& out) const;
    void collectAll(const Node* node, std::vector<Point>& out) const;
    void subdivide(Node* node);
};

class LSMTree {
public:
    explicit LSMTree(const Rect& globalBounds, std::size_t baseCapacity = 8, std::size_t maxLevels = 4);
    void insert(const Point& p);
    std::vector<Point> rangeQuery(const Rect& range) const;

private:
    struct Level {
        std::unique_ptr<Quadtree> tree;
        std::size_t capacity;
        std::size_t count;

        Level(const Rect& bounds, std::size_t cap)
            : tree(std::make_unique<Quadtree>(bounds)), capacity(cap), count(0) {};
    };

    std::vector<Level> levels_;
    Rect globalBounds_;

    void mergeLevel(std::size_t idx);
};

} // namespace spatial
