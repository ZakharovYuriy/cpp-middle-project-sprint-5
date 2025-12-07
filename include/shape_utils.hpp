#pragma once
#include "geometry.hpp"
#include <utility>
#include <vector>

namespace geometry::utils {

std::vector<Shape> ParseShapes(std::string_view input);

std::vector<std::pair<Shape, Shape>> FindAllCollisions(std::span<const Shape> shapes);

std::optional<Shape> FindHighestShape(std::span<const Shape> shapes);

}  // namespace geometry::utils