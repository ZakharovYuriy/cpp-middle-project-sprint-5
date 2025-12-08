#include "geometry.hpp"

#include <format>
#include <gtest/gtest.h>

using namespace geometry;

TEST(GeometryTest, PointOperations) {
    const Point2D p1{3.0, 4.0};
    const Point2D p2{1.0, -2.0};

    EXPECT_EQ(p1 + p2, (Point2D{4.0, 2.0}));
    EXPECT_EQ(p1 - p2, (Point2D{2.0, 6.0}));
    EXPECT_DOUBLE_EQ(p1.Dot(p2), -5.0);
    EXPECT_DOUBLE_EQ(p1.Cross(p2), -10.0);
    EXPECT_DOUBLE_EQ(p1.Length(), 5.0);
    EXPECT_DOUBLE_EQ(p1.DistanceTo(p2), std::sqrt(40.0));

    const auto normalized = p1.Normalize();
    EXPECT_NEAR(normalized.Length(), 1.0, 1e-9);
}

TEST(GeometryTest, LineAndBoundingBox) {
    Line line{{0, 0}, {3, 4}};
    const auto box = line.BoundBox();

    EXPECT_DOUBLE_EQ(line.Length(), 5.0);
    EXPECT_EQ(line.Center(), (Point2D{1.5, 2.0}));
    EXPECT_DOUBLE_EQ(box.min_x, 0.0);
    EXPECT_DOUBLE_EQ(box.max_x, 3.0);
    EXPECT_DOUBLE_EQ(box.min_y, 0.0);
    EXPECT_DOUBLE_EQ(box.max_y, 4.0);
    EXPECT_TRUE(box.Overlaps(BoundingBox{2, 3, 4, 5}));
    EXPECT_FALSE(box.Overlaps(BoundingBox{4.1, 0, 6, 1}));
}

TEST(GeometryTest, FormatterVectorPoint2D) {
    const std::vector<Point2D> points{{0, 0}, {1.0, 2.0}};

    const auto inline_result = std::format("{}", points);
    EXPECT_EQ(inline_result, "[(0.00, 0.00) (1.00, 2.00)]");

    const auto multiline_result = std::format("{:new_line}", points);
    EXPECT_EQ(multiline_result, "[\n\t(0.00, 0.00)\n\t(1.00, 2.00)\n]");
}
