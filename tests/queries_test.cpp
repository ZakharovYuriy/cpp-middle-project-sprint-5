#include "queries.hpp"

#include <cmath>
#include <gtest/gtest.h>
#include <tuple>

using namespace geometry;
using namespace geometry::queries;

TEST(QueriesTest, DistanceToPointCalculatedForDifferentShapes) {
    const Point2D point{0.0, 0.0};
    const Shape circle = Circle{{0, 0}, 2.0};
    const Shape line = Line{{0, 0}, {0, 4}};

    EXPECT_DOUBLE_EQ(DistanceToPoint(circle, point), 0.0);
    EXPECT_DOUBLE_EQ(DistanceToPoint(line, Point2D{3, 0}), 3.0);
}

TEST(QueriesTest, BoundingBoxHelpersWork) {
    const Shape rect = Rectangle{{1, 1}, 2.0, 3.0};
    const Shape triangle = Triangle{{0, 0}, {1, 0}, {0, 1}};

    const auto rect_bb = GetBoundBox(rect);
    EXPECT_DOUBLE_EQ(rect_bb.min_x, 1.0);
    EXPECT_DOUBLE_EQ(rect_bb.max_y, 4.0);
    EXPECT_TRUE(BoundingBoxesOverlap(rect, triangle));
}

TEST(QueriesTest, DistanceBetweenShapesSupportedTypesOnly) {
    const Shape c1 = Circle{{0, 0}, 1.0};
    const Shape c2 = Circle{{5, 0}, 1.0};
    const Shape l1 = Line{{0, 0}, {3, 0}};
    const Shape l2 = Line{{0, 4}, {3, 4}};
    const Shape tri = Triangle{{0, 0}, {1, 0}, {0, 1}};

    auto circles = DistanceBetweenShapes(c1, c2);
    ASSERT_TRUE(circles.has_value());
    EXPECT_DOUBLE_EQ(*circles, 3.0);

    auto lines = DistanceBetweenShapes(l1, l2);
    ASSERT_TRUE(lines.has_value());
    EXPECT_DOUBLE_EQ(*lines, 4.0);

    EXPECT_FALSE(DistanceBetweenShapes(c1, tri).has_value());
}

TEST(QueriesTest, HeightHelperUsesShapeSpecificLogic) {
    const Shape rect = Rectangle{{0, 0}, 2.0, 3.0};
    const Shape circle = Circle{{0, 5}, 1.5};

    EXPECT_DOUBLE_EQ(GetHeight(rect), 3.0);
    EXPECT_DOUBLE_EQ(GetHeight(circle), 6.5);
}

TEST(QueriesTest, DistanceToPointSupportsAllShapes) {
    const Point2D origin{0.0, 0.0};
    const Shape triangle = Triangle{{0, 0}, {2, 0}, {0, 2}};
    const Shape rect = Rectangle{{1, 1}, 2.0, 3.0};
    const Shape regular = RegularPolygon{{0, 0}, 1.0, 4};
    const Shape polygon = Polygon{{{0, 0}, {2, 0}, {2, 2}, {0, 2}}};

    EXPECT_DOUBLE_EQ(DistanceToPoint(triangle, origin), 0.0);
    EXPECT_NEAR(DistanceToPoint(rect, origin), std::sqrt(2.0), 1e-9);
    EXPECT_NEAR(DistanceToPoint(regular, origin), std::sqrt(0.5), 1e-9);
    EXPECT_NEAR(DistanceToPoint(polygon, Point2D{1, 1}), std::sqrt(2.0), 1e-9);
}

TEST(QueriesTest, BoundBoxHeightAndOverlapCoverAllShapes) {
    const Shape triangle = Triangle{{0, 0}, {2, 0}, {0, 3}};
    const Shape rect = Rectangle{{1, 1}, 2.0, 3.0};
    const Shape regular = RegularPolygon{{0, 0}, 1.0, 6};
    const Shape circle = Circle{{0, 0.5}, 2.0};
    const Shape polygon = Polygon{{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}};

    const auto tri_box = GetBoundBox(triangle);
    EXPECT_DOUBLE_EQ(tri_box.max_y, 3.0);
    EXPECT_DOUBLE_EQ(GetHeight(triangle), 3.0);

    const auto poly_box = GetBoundBox(polygon);
    EXPECT_DOUBLE_EQ(poly_box.min_x, -1.0);
    EXPECT_DOUBLE_EQ(poly_box.max_y, 1.0);
    EXPECT_TRUE(BoundingBoxesOverlap(rect, polygon));
    EXPECT_TRUE(BoundingBoxesOverlap(regular, circle));

    EXPECT_DOUBLE_EQ(GetHeight(regular), 1.0);
    EXPECT_DOUBLE_EQ(GetHeight(polygon), 2.0);
}
