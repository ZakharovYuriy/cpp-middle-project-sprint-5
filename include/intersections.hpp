#pragma once
#include "geometry.hpp"
#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>

namespace geometry::intersections {

/*
* ?>ø‘?‘? ?>‘? õ?ñ‘?óø õç‘?ç‘?ç‘Øç?ñü ?ç?‘? ??‘??‘? ‘"ñ?‘?‘?ø?ñ
*
* ÷‘?ç+‘?ç‘'‘?‘? ?‘??ø?ñú??ø‘'‘? ??ú????‘?‘'‘? ?ø‘:??ç?ñ‘? õç‘?ç‘?ç‘Øç?ñü ‘'?>‘?ó? ?>‘? ‘?>ç?‘?‘?‘%ñ‘: ó??+ñ?ø‘Åñü ‘"ñ?‘?‘?:
*    - Line   & Line
*    - Line   & Circle
*    - Circle & Circle
*
* ">‘? ?‘?ç‘: ?‘?‘'ø>‘??‘<‘: ‘'‘?ç+‘?ç‘'‘?‘? ?‘<+‘??‘?ñ‘'‘? ñ‘?ó>‘?‘Øç?ñç std::logic_error
*/
class IntersectionVisitor {
public:
    std::optional<Point2D> operator()(const Line &line1, const Line &line2) const {
        const Point2D p = line1.start;
        const Point2D r = line1.end - line1.start;
        const Point2D q = line2.start;
        const Point2D s = line2.end - line2.start;

        const double rxs = r.Cross(s);
        if (std::abs(rxs) < 1e-9) {
            // Parallel or collinear lines - no unique intersection within segments.
            return std::nullopt;
        }

        const double t = (q - p).Cross(s) / rxs;
        const double u = (q - p).Cross(r) / rxs;

        if (t < 0.0 || t > 1.0 || u < 0.0 || u > 1.0) {
            return std::nullopt;
        }

        return p + r * t;
    }

    std::optional<Point2D> operator()(const Line &line, const Circle &circle) const {
        const Point2D d = line.end - line.start;
        const Point2D f = line.start - circle.center_p;

        const double a = d.Dot(d);
        const double b = 2.0 * f.Dot(d);
        const double c = f.Dot(f) - circle.radius * circle.radius;

        const double discriminant = b * b - 4.0 * a * c;
        if (discriminant < 0.0 || std::abs(a) < 1e-12) {
            return std::nullopt;
        }

        const double sqrt_disc = std::sqrt(discriminant);
        const double t1 = (-b - sqrt_disc) / (2.0 * a);
        const double t2 = (-b + sqrt_disc) / (2.0 * a);
        auto is_valid_param = [](double t) { return t >= 0.0 && t <= 1.0; };

        if (is_valid_param(t1)) {
            return line.start + d * t1;
        }
        if (is_valid_param(t2)) {
            return line.start + d * t2;
        }

        return std::nullopt;
    }

    std::optional<Point2D> operator()(const Circle &circle, const Line &line) const { return (*this)(line, circle); }

    std::optional<Point2D> operator()(const Circle &c1, const Circle &c2) const {
        const Point2D p0 = c1.center_p;
        const Point2D p1 = c2.center_p;
        const double r0 = c1.radius;
        const double r1 = c2.radius;

        const double d = p0.DistanceTo(p1);
        if (d == 0.0 || d > r0 + r1 || d < std::abs(r0 - r1)) {
            // No intersection or infinite number of intersections.
            return std::nullopt;
        }

        const double a = (r0 * r0 - r1 * r1 + d * d) / (2.0 * d);
        const double h_sq = r0 * r0 - a * a;
        if (h_sq < 0.0) {
            return std::nullopt;
        }
        const double h = std::sqrt(std::max(0.0, h_sq));

        const Point2D direction = (p1 - p0) / d;
        const Point2D p2 = p0 + direction * a;

        if (h == 0.0) {
            // Tangent circles.
            return p2;
        }

        const Point2D offset{-direction.y * h, direction.x * h};
        const Point2D i1 = p2 + offset;
        const Point2D i2 = p2 - offset;

        // Return deterministic intersection.
        if (i1.x < i2.x || (i1.x == i2.x && i1.y <= i2.y)) {
            return i1;
        }
        return i2;
    }

    template <typename Shape1, typename Shape2>
    std::optional<Point2D> operator()(const Shape1 &, const Shape2 &) const {
        throw std::logic_error("Unsupported intersection types");
    }
};

inline std::optional<Point2D> GetIntersectPoint(const Shape &shape1, const Shape &shape2) {
    return std::visit(IntersectionVisitor{}, shape1, shape2);
}

}  // namespace geometry::intersections
