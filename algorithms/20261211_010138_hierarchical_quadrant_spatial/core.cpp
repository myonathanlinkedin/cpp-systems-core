#include <map>
#include <set>

#pragma once
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <cstddef>

struct Point {
    double x;
    double y;
    std::string id;
    Point() = default;
    Point(double x_, double y_, const std::string& id_) : x(x_), y(y_), id(id_) {};
};

struct QuadrantKey {
    int qx;
    int qy;
    bool operator==(const QuadrantKey& other) const noexcept {
        return qx == other.qx && qy == other.qy;
    };
};

struct QuadrantKeyHash {
    std::size_t operator()(const QuadrantKey& k) const noexcept {
        // Simple combine hash
        return (static_cast<std::size_t>(k.qx) << 32) ^ static_cast<std::size_t>(k.qy);
    };
};

class SpatialLSMTree {
public:
    explicit SpatialLSMTree(std::size_t memThreshold = 100);
    void insert(const Point& p);
    std::vector<Point> rangeQuery(double xmin, double xmax,
                                  double ymin, double ymax) const;
private:
    struct Level {
        bool mutableLevel; // true only for level 0
        std::unordered_map<QuadrantKey, std::vector<Point>, QuadrantKeyHash> data;
        Level(bool mutableFlag = false) : mutableLevel(mutableFlag) {};
    };

    std::size_t memThreshold_;
    std::vector<Level> levels_;

    QuadrantKey computeKey(const Point& p, std::size_t depth) const noexcept;
    void compactLevel(std::size_t idx);
    void queryLevel(const Level& lvl, double xmin, double xmax,
                    double ymin, double ymax, std::vector<Point>& out) const;
};

SpatialLSMTree::SpatialLSMTree(std::size_t memThreshold)
    : memThreshold_(memThreshold) {
    // Level 0 is mutable
    levels_.emplace_back(true);
}

QuadrantKey SpatialLSMTree::computeKey(const Point& p, std::size_t depth) const noexcept {
    // Scale coordinates to [0,1) assuming input already normalized.
    // For generic coordinates we map using a large constant factor.
    const double scale = std::pow(2.0, static_cast<double>(depth));
    int qx = static_cast<int>(std::floor(p.x * scale));
    int qy = static_cast<int>(std::floor(p.y * scale));
    return QuadrantKey{qx, qy};
}

void SpatialLSMTree::insert(const Point& p) {
    // Insert into mutable level (level 0)
    QuadrantKey key = computeKey(p, 0);
    auto& bucket = levels_[0].data[key];
    bucket.push_back(p);

    // Trigger compaction if threshold exceeded
    std::size_t total = 0;
    for (const auto& kv : levels_[0].data) {
        total += kv.second.size();
    }
    if (total > memThreshold_) {
        compactLevel(0);
    }
}

void SpatialLSMTree::compactLevel(std::size_t idx) {
    // Ensure next level exists
    if (idx + 1 >= levels_.size()) {
        levels_.emplace_back(false);
    }
    Level& src = levels_[idx];
    Level& dst = levels_[idx + 1];
    std::size_t depth = idx + 1; // deeper level => finer quadrants

    // Move each bucket to the destination level, recomputing quadrant key
    for (auto& kv : src.data) {
        for (Point& p : kv.second) {
            QuadrantKey newKey = computeKey(p, depth);
            auto& dstBucket = dst.data[newKey];
            dstBucket.push_back(std::move(p));
        }
    }
    src.data.clear();

    // Optional: if destination exceeds threshold, recursively compact
    std::size_t dstTotal = 0;
    for (const auto& kv : dst.data) {
        dstTotal += kv.second.size();
    }
    if (dstTotal > memThreshold_) {
        compactLevel(idx + 1);
    }
}

void SpatialLSMTree::queryLevel(const Level& lvl, double xmin, double xmax,
                               double ymin, double ymax,
                               std::vector<Point>& out) const {
    // Determine depth of this level (0 for mutable, else index)
    std::size_t depth = &lvl - &levels_[0]; // pointer arithmetic safe because levels_ is contiguous
    double scale = std::pow(2.0, static_cast<double>(depth));
    int qx_min = static_cast<int>(std::floor(xmin * scale));
    int qx_max = static_cast<int>(std::floor(xmax * scale));
    int qy_min = static_cast<int>(std::floor(ymin * scale));
    int qy_max = static_cast<int>(std::floor(ymax * scale));

    for (int qx = qx_min; qx <= qx_max; ++qx) {
        for (int qy = qy_min; qy <= qy_max; ++qy) {
            QuadrantKey key{qx, qy};
            auto it = lvl.data.find(key);
            if (it != lvl.data.end()) {
                const std::vector<Point>& bucket = it->second;
                for (const Point& p : bucket) {
                    if (p.x >= xmin && p.x <= xmax && p.y >= ymin && p.y <= ymax) {
                        out.push_back(p);
                    }
                }
            }
        }
    }
}

std::vector<Point> SpatialLSMTree::rangeQuery(double xmin, double xmax,
                                              double ymin, double ymax) const {
    std::vector<Point> result;
    for (const Level& lvl : levels_) {
        queryLevel(lvl, xmin, xmax, ymin, ymax, result);
    }
    return result;
}
