#include "shape_utils.hpp"

#include <gtest/gtest.h>
#include <optional>
#include <ranges>
#include <variant>

using namespace geometry;
using namespace geometry::utils;

namespace geometry::utils {
std::optional<Shape> MakeCircle(const std::vector<double> &v);
std::optional<Shape> MakeLine(const std::vector<double> &v);
std::optional<Shape> MakeTriangle(const std::vector<double> &v);
std::optional<Shape> MakeRectangle(const std::vector<double> &v);
std::optional<Shape> MakePolygon(const std::vector<double> &v);
}  // namespace geometry::utils

TEST(ShapeUtilsTest, ParseShapesSkipsInvalidTokens) {
    auto shapes = ParseShapes("circle 0 0 1.5; line 0 0 1 1; polygon 0 0 2 5; bad; circle 0 0 -1");

    ASSERT_EQ(shapes.size(), 3);
    EXPECT_TRUE(std::holds_alternative<Circle>(shapes[0]));
    EXPECT_TRUE(std::holds_alternative<Line>(shapes[1]));
    EXPECT_TRUE(std::holds_alternative<RegularPolygon>(shapes[2]));
}

TEST(ShapeUtilsTest, FindAllCollisionsUsesBoundingBoxes) {
    std::vector<Shape> shapes = {Rectangle{{0, 0}, 2.0, 2.0}, Circle{{1, 1}, 0.5}, Line{{5, 5}, {6, 6}}};

    auto collisions = FindAllCollisions(shapes);
    ASSERT_EQ(collisions.size(), 1);
    EXPECT_TRUE(std::holds_alternative<Rectangle>(collisions.front().first));
    EXPECT_TRUE(std::holds_alternative<Circle>(collisions.front().second));
}

TEST(ShapeUtilsTest, FindAllCollisionsCoversAllShapes) {
    std::vector<Shape> shapes = {Line{{0, 0}, {1, 1}}, Triangle{{0, 0}, {1, 0}, {0, 1}},
                                 Rectangle{{0, 0}, 2.0, 2.0}, RegularPolygon{{0, 0}, 1.0, 5},
                                 Circle{{0.5, 0.5}, 0.5}, Polygon{{{3, 3}, {4, 3}, {4, 4}, {3, 4}}}};

    auto collisions = FindAllCollisions(shapes);
    ASSERT_FALSE(collisions.empty());

    auto polygon_involved = std::ranges::any_of(collisions, [](const auto &pair) {
        return std::holds_alternative<Polygon>(pair.first) || std::holds_alternative<Polygon>(pair.second);
    });
    EXPECT_FALSE(polygon_involved);
}

TEST(ShapeUtilsTest, FindHighestShapeReturnsMaxHeight) {
    std::vector<Shape> shapes = {Line{{0, 0}, {0, 5}}, Circle{{0, 10}, 1.0}, Rectangle{{0, 0}, 2.0, 2.0},
                                 RegularPolygon{{0, 20}, 5.0, 6}, Polygon{{{0, 0}, {2, 0}, {2, 1}, {0, 1}}}};

    auto highest = FindHighestShape(shapes);
    ASSERT_TRUE(highest.has_value());
    EXPECT_TRUE(std::holds_alternative<RegularPolygon>(*highest));
}

TEST(ShapeUtilsTest, MakeFunctionsValidateInput) {
    EXPECT_FALSE(MakeCircle({0, 0, -1}).has_value());
    EXPECT_FALSE(MakeCircle({0, 0}).has_value());

    EXPECT_FALSE(MakeLine({0, 0, 1}).has_value());

    EXPECT_FALSE(MakeTriangle({0, 0, 1, 0}).has_value());

    EXPECT_FALSE(MakeRectangle({0, 0, 2, -1}).has_value());
    EXPECT_FALSE(MakeRectangle({0, 0, 2}).has_value());

    EXPECT_FALSE(MakePolygon({0, 0, 1, 2}).has_value());   // sides < 3
    EXPECT_FALSE(MakePolygon({0, 0, 1, 3.5}).has_value()); // sides not integer
}

TEST(ShapeUtilsTest, MakeFunctionsReturnExpectedShapes) {
    auto circle = MakeCircle({0, 0, 1.5});
    auto line = MakeLine({0, 0, 1, 1});
    auto triangle = MakeTriangle({0, 0, 1, 0, 0, 1});
    auto rectangle = MakeRectangle({0, 0, 2, 3});
    auto polygon = MakePolygon({0, 0, 1, 4});

    ASSERT_TRUE(circle.has_value());
    ASSERT_TRUE(line.has_value());
    ASSERT_TRUE(triangle.has_value());
    ASSERT_TRUE(rectangle.has_value());
    ASSERT_TRUE(polygon.has_value());

    EXPECT_TRUE(std::holds_alternative<Circle>(*circle));
    EXPECT_TRUE(std::holds_alternative<Line>(*line));
    EXPECT_TRUE(std::holds_alternative<Triangle>(*triangle));
    EXPECT_TRUE(std::holds_alternative<Rectangle>(*rectangle));
    EXPECT_TRUE(std::holds_alternative<RegularPolygon>(*polygon));
}
