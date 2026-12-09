#include <vector>
#include <utility>

#include "core.hpp"
#include <stack>
#include <algorithm>
#include <cstring> // std::memcpy

namespace pccompress {

// ---------- Helper Functions ----------
static Point3D computeCentroid(const std::vector<Point3D>& pts) {
    Point3D c;
    if (pts.empty()) return c;
    for (const auto& p : pts) {
        c.x += p.x;
        c.y += p.y;
        c.z += p.z;
    }
    float inv = 1.0f / static_cast<float>(pts.size());
    c.x *= inv; c.y *= inv; c.z *= inv;
    return c;
}

// Returns true if all points lie within epsilon of the centroid.
static bool withinEpsilon(const std::vector<Point3D>& pts, const Point3D& centroid, float epsilon) {
    float eps2 = epsilon * epsilon;
    for (const auto& p : pts) {
        float dx = p.x - centroid.x;
        float dy = p.y - centroid.y;
        float dz = p.z - centroid.z;
        if (dx*dx + dy*dy + dz*dz > eps2) return false;
    }
    return true;
}

// Subdivide space into 8 octants relative to a bounding box.
static void subdivide(const OctreeNode* node,
                      const Point3D& minB,
                      const Point3D& maxB,
                      std::vector<OctreeNode*>& outChildren,
                      std::vector<Point3D>& outMins,
                      std::vector<Point3D>& outMaxs) {
    Point3D mid{ (minB.x + maxB.x) * 0.5f,
                (minB.y + maxB.y) * 0.5f,
                (minB.z + maxB.z) * 0.5f };
    outChildren.resize(8, nullptr);
    outMins.resize(8);
    outMaxs.resize(8);
    for (int i = 0; i < 8; ++i) {
        Point3D childMin = minB;
        Point3D childMax = maxB;
        // X
        if (i & 1) childMin.x = mid.x; else childMax.x = mid.x;
        // Y
        if (i & 2) childMin.y = mid.y; else childMax.y = mid.y;
        // Z
        if (i & 4) childMin.z = mid.z; else childMax.z = mid.z;
        outMins[i] = childMin;
        outMaxs[i] = childMax;
    }
}

// Build octree recursively respecting the error bound.
static OctreeNode* buildOctree(const std::vector<Point3D>& pts,
                               const Point3D& minB,
                               const Point3D& maxB,
                               float epsilon) {
    OctreeNode* node = new OctreeNode();
    node->centroid = computeCentroid(pts);
    if (withinEpsilon(pts, node->centroid, epsilon) || pts.size() <= 1) {
        node->points = pts; // leaf
        node->isLeaf = true;
        return node;
    }
    // otherwise split
    node->isLeaf = false;
    std::vector<OctreeNode*> children;
    std::vector<Point3D> childMins, childMaxs;
    subdivide(node, minB, maxB, children, childMins, childMaxs);
    // allocate child vectors
    std::vector<std::vector<Point3D>> childPoints(8);
    for (const auto& p : pts) {
        int idx = 0;
        if (p.x > (minB.x + maxB.x) * 0.5f) idx |= 1;
        if (p.y > (minB.y + maxB.y) * 0.5f) idx |= 2;
        if (p.z > (minB.z + maxB.z) * 0.5f) idx |= 4;
        childPoints[idx].push_back(p);
    }
    for (int i = 0; i < 8; ++i) {
        if (!childPoints[i].empty()) {
            node->children[i] = buildOctree(childPoints[i],
                                            childMins[i],
                                            childMaxs[i],
                                            epsilon);
        }
    }
    return node;
}

// Serialize octree leaf nodes into a flat buffer.
// Format per leaf: uint32_t count, float x, y, z (centroid)
static void serializeLeaves(const OctreeNode* root, std::vector<uint8_t>& out) {
    std::stack<const OctreeNode*> st;
    st.push(root);
    while (!st.empty()) {
        const OctreeNode* cur = st.top(); st.pop();
        if (cur->isLeaf) {
            uint32_t cnt = static_cast<uint32_t>(cur->points.size());
            out.insert(out.end(),
                       reinterpret_cast<const uint8_t*>(&cnt),
                       reinterpret_cast<const uint8_t*>(&cnt) + sizeof(cnt));
            out.insert(out.end(),
                       reinterpret_cast<const uint8_t*>(&cur->centroid.x),
                       reinterpret_cast<const uint8_t*>(&cur->centroid.x) + sizeof(float));
            out.insert(out.end(),
                       reinterpret_cast<const uint8_t*>(&cur->centroid.y),
                       reinterpret_cast<const uint8_t*>(&cur->centroid.y) + sizeof(float));
            out.insert(out.end(),
                       reinterpret_cast<const uint8_t*>(&cur->centroid.z),
                       reinterpret_cast<const uint8_t*>(&cur->centroid.z) + sizeof(float));
        } else {
            for (int i = 0; i < 8; ++i) {
                if (cur->children[i]) st.push(cur->children[i]);
            }
        }
    }
}

// Deserialize buffer back into leaf list.
static std::vector<std::pair<Point3D, uint32_t>> deserializeLeaves(const std::vector<uint8_t>& data) {
    std::vector<std::pair<Point3D, uint32_t>> leaves;
    size_t pos = 0;
    while (pos + sizeof(uint32_t) + 3 * sizeof(float) <= data.size()) {
        uint32_t cnt;
        std::memcpy(&cnt, data.data() + pos, sizeof(cnt));
        pos += sizeof(cnt);
        Point3D c;
        std::memcpy(&c.x, data.data() + pos, sizeof(float)); pos += sizeof(float);
        std::memcpy(&c.y, data.data() + pos, sizeof(float)); pos += sizeof(float);
        std::memcpy(&c.z, data.data() + pos, sizeof(float)); pos += sizeof(float);
        leaves.emplace_back(c, cnt);
    }
    return leaves;
}

// ---------- Public API ----------
std::vector<uint8_t> compress(const std::vector<Point3D>& points, float epsilon) {
    std::vector<uint8_t> buffer;
    if (points.empty()) return buffer;

    // Compute global bounding box.
    Point3D minB = points.front();
    Point3D maxB = points.front();
    for (const auto& p : points) {
        minB.x = std::min(minB.x, p.x);
        minB.y = std::min(minB.y, p.y);
        minB.z = std::min(minB.z, p.z);
        maxB.x = std::max(maxB.x, p.x);
        maxB.y = std::max(maxB.y, p.y);
        maxB.z = std::max(maxB.z, p.z);
    }

    OctreeNode* root = buildOctree(points, minB, maxB, epsilon);
    serializeLeaves(root, buffer);
    delete root;
    return buffer;
}

std::vector<Point3D> decompress(const std::vector<uint8_t>& data) {
    std::vector<Point3D> out;
    auto leaves = deserializeLeaves(data);
    for (const auto& leaf : leaves) {
        const Point3D& c = leaf.first;
        uint32_t cnt = leaf.second;
        for (uint32_t i = 0; i < cnt; ++i) {
            out.push_back(c); // replicate centroid as representative point
        }
    }
    return out;
}

} // namespace pccompress
