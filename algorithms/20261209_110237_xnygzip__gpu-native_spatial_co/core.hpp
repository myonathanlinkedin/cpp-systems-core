#pragma once
#include "types.hpp"
#include <vector>
#include <cstdint>

namespace pccompress {

// Compress a point cloud with an error bound epsilon.
// Returns a binary buffer that can be fed to decompress().
std::vector<uint8_t> compress(const std::vector<Point3D>& points, float epsilon);

// Decompress a binary buffer produced by compress().
// Returns a point cloud approximating the original within the same epsilon.
std::vector<Point3D> decompress(const std::vector<uint8_t>& data);

} // namespace pccompress
