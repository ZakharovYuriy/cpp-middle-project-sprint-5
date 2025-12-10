#include "intersections.hpp"

#include <cmath>
#include <gtest/gtest.h>

using namespace geometry;
using intersections::IntersectionVisitor;
using intersections::GetIntersectPoint;

TEST(IntersectionsTest, LineLineIntersectionFound) {
    const Line l1{{0, 0}, {1, 1}};
    const Line l2{{0, 1}, {1, 0}};

    auto point = IntersectionVisitor{}(l1, l2);
    ASSERT_TRUE(point.has_value());
    EXPECT_NEAR(point->x, 0.5, 1e-9);
    EXPECT_NEAR(point->y, 0.5, 1e-9);
}

TEST(IntersectionsTest, LineCircleIntersectionFound) {
    const Line l{{-2, 0}, {2, 0}};
    const Circle c{{0, 0}, 1.0};

    auto point = IntersectionVisitor{}(l, c);
    ASSERT_TRUE(point.has_value());
    EXPECT_NEAR(point->x, -1.0, 1e-9);
    EXPECT_NEAR(point->y, 0.0, 1e-9);
}

TEST(IntersectionsTest, CircleLineIsSymmetric) {
    const Line l{{-2, 0}, {2, 0}};
    const Circle c{{0, 0}, 1.0};

    auto point = IntersectionVisitor{}(c, l);
    ASSERT_TRUE(point.has_value());
    EXPECT_NEAR(point->x, -1.0, 1e-9);
}

TEST(IntersectionsTest, CircleCircleChoosesDeterministicPoint) {
    const Circle c1{{-1, 0}, 2.0};
    const Circle c2{{1, 0}, 2.0};

    auto point = IntersectionVisitor{}(c1, c2);
    ASSERT_TRUE(point.has_value());
    EXPECT_NEAR(point->x, 0.0, 1e-9);
    EXPECT_NEAR(point->y, -std::sqrt(3.0), 1e-9);
}

TEST(IntersectionsTest, UnsupportedCombinationThrows) {
    IntersectionVisitor visitor;
    const Triangle tri{{0, 0}, {1, 0}, {0, 1}};
    const Rectangle rect{{0, 0}, 1.0, 1.0};

    EXPECT_THROW(visitor(tri, rect), std::logic_error);
}
