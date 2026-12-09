#pragma once
#include <vector>
#include <cstdint>
#include <cmath>

namespace pccompress {

struct Point3D {
    float x{};
    float y{};
    float z{};

    Point3D() = default;
    Point3D(float xx, float yy, float zz) : x(xx), y(yy), z(zz) {}
};

inline float distance(const Point3D& a, const Point3D& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// Octree node used only internally; defined here for test visibility if needed.
struct OctreeNode {
    Point3D centroid{};
    std::vector<Point3D> points;          // points stored only in leaf
    OctreeNode* children[8]{};             // nullptr for leaf
    bool isLeaf{true};

    OctreeNode() = default;
    ~OctreeNode() {
        for (OctreeNode* c : children) delete c;
    }
};

} // namespace pccompress
