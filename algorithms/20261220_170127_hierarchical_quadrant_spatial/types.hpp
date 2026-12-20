#pragma once

#include <string>
#include <vector>

namespace spatial {

struct Point {
    double x{};
    double y{};
    std::string id;

    Point() = default;
    Point(double x_, double y_, const std::string& id_) : x(x_), y(y_), id(id_) {}
};

struct Rect {
    double minX{};
    double minY{};
    double maxX{};
    double maxY{};

    Rect() = default;
    Rect(double minX_, double minY_, double maxX_, double maxY_)
        : minX(minX_), minY(minY_), maxX(maxX_), maxY(maxY_) {}

    bool contains(const Point& p) const {
        return p.x >= minX && p.x <= maxX && p.y >= minY && p.y <= maxY;
    }

    bool intersects(const Rect& other) const {
        return !(other.maxX < minX || other.minX > maxX ||
                 other.maxY < minY || other.minY > maxY);
    }
};

} // namespace spatial
