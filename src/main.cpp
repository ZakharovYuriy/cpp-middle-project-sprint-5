#include "convex_hull.hpp"
#include "geometry.hpp"
#include "intersections.hpp"
#include "queries.hpp"
#include "shape_utils.hpp"
#include "triangulation.hpp"
#include "visualization.hpp"

#include <algorithm>
#include <functional>
#include <print>
#include <ranges>
#include <tuple>

using namespace geometry;

namespace rng = std::ranges;
namespace views = std::ranges::views;

namespace {
bool isSupportedShape(const Shape &shape) {
    return std::holds_alternative<Line>(shape) || std::holds_alternative<Circle>(shape);
}

}  // namespace

/*
 * Используйте ranges чтобы оставить только фигуры,
 * поддерживающие возможность находить пересечения между собой
 *
 * Затем примените монадический интерфейс для обработки результатов:
 *     - Пересечение найдено в точке A между фигурами B и C
 *     - Фигуры B и C не пересекаются
 */
void PrintAllIntersections(const Shape &shape, std::span<const Shape> others) {
    std::println("\n=== Intersections ===");
    if (!isSupportedShape(shape))
        return;

    auto intersections = others | std::views::filter([](const Shape &other) { return isSupportedShape(other); }) |
                         std::views::transform([&](const Shape &other) {
                             auto intersection = intersections::GetIntersectPoint(shape, other);
                             return intersection
                                 .transform([&](auto point) {
                                     std::println("The intersection is found at point {} between figures {} and {}",
                                                  point, shape, other);
                                     return point;
                                 })
                                 .or_else([&]() -> decltype(intersection) {
                                     std::println("Figures {} and {} do not intersect", shape, other);
                                     return std::nullopt;
                                 });
                         });
    std::ranges::for_each(intersections, [](auto &&) {});
}

void PrintDistancesFromPointToShapes(Point2D p, std::span<const Shape> shapes) {
    std::println("\n=== Distance from Point Test ===");

    auto first_five = shapes | views::take(5) | views::transform([&](const Shape &shape) {
                          return std::pair{std::cref(shape), queries::DistanceToPoint(shape, p)};
                      });

    std::ranges::for_each(first_five, [&](const auto &item) {
        std::println("Distance from point {} to shape {} is {:.2f}", p, item.first.get(), item.second);
    });
}

void PerformShapeAnalysis(std::span<const Shape> shapes) {
    std::println("\n=== Shape Analysis ===");

    auto collisions = utils::FindAllCollisions(shapes);
    if (collisions.empty()) {
        std::println("No intersections found");
    } else {
        std::ranges::for_each(collisions, [](const auto &pair) {
            const auto &[a, b] = pair;
            std::println("Intersecting shapes found: {} and {}", a, b);
        });
    }

    if (auto highest = utils::FindHighestShape(shapes)) {
        std::println("Tallest shape: {}", *highest);
    } else {
        std::println("No shapes available for analysis");
    }

    auto distances =
        shapes | views::enumerate | views::transform([&](auto indexed) {
            auto [i, a] = indexed;
            return views::iota(i + 1, static_cast<long long>(shapes.size())) | views::transform([&, a](long long j) {
                       return std::tuple{i, j, queries::DistanceBetweenShapes(a, shapes[j])};
                   });
        }) |
        views::join | views::filter([](const auto &item) { return std::get<2>(item).has_value(); });

    bool printed = false;
    std::ranges::for_each(distances, [&](const auto &item) {
        auto [i, j, dist] = item;
        std::println("Distance between shapes {} and {} is {:.2f}", shapes[static_cast<size_t>(i)],
                     shapes[static_cast<size_t>(j)], *dist);
        printed = true;
    });

    if (!printed) {
        std::println("No shape pairs support distance calculation");
    }
}

void PerformExtraShapeAnalysis(std::span<const Shape> shapes) {
    std::println("\n=== Shape Extra Analysis ===");

    auto high_shapes =
        shapes | views::filter([](const Shape &s) { return queries::GetHeight(s) > 50.0; }) | views::take(3);
    std::ranges::for_each(high_shapes, [](const Shape &shape) { std::println("Shape above 50.0: {}", shape); });

    if (!shapes.empty()) {
        auto [min_it, max_it] = std::ranges::minmax_element(shapes, std::ranges::less{}, queries::GetHeight);
        std::println("Shape with minimum height: {}", *min_it);
        std::println("Shape with maximum height: {}", *max_it);
    } else {
        std::println("No shapes for extra analysis");
    }
}

int main() {
    std::vector<Shape> shapes = utils::ParseShapes("circle 0 0 1.5; line 1 2 3 4; polygon 0 0 2 5; triangle 0 0 1 0 "
                                                   "0.5 1; polygon 0 0 1 2; badshape; circle 0 0 -1");
    std::println("Parsed {} shapes", shapes.size());

    // Выведите индекс каждой фигуры и её высоту
    for (const auto &[idx, shape] : shapes | views::enumerate) {
        std::println("Shape {} height: {:.2f}", idx, queries::GetHeight(shape));
    }

    //
    // Вызываем разработанные функции
    //
    PrintAllIntersections(shapes[0], shapes);

    PrintDistancesFromPointToShapes(Point2D{10.0, 10.0}, shapes);

    PerformShapeAnalysis(shapes);

    PerformExtraShapeAnalysis(shapes);

    //
    // Рисуем все фигуры
    //
    // Важно: после изучения графика - нажмите Enter чтобы продолжить выполнение и построить 2ой график
    //
    geometry::visualization::Draw(shapes);

    //
    // Формируем список из вершин всех фигур
    //
    std::vector<Point2D> points;

    auto append_points = [&points](auto &&container) {
        for (const auto &p : container) {
            points.push_back(p);
        }
    };

    std::ranges::for_each(shapes, [&](const Shape &shape) {
        std::visit([&](const auto &s) { append_points(s.Vertices()); }, shape);
    });

    //
    // Находим список точек, для построения выпуклой оболочки - convex hull - алгоритмом Грэхема
    // Создаём из них объект класса `Polygon` и добавляем его в список shapes
    // Рисуем все фигуры
    //

    auto points_for_hull = points;
    if (auto hull = convex_hull::GrahamScan(points_for_hull); hull.has_value()) {
        shapes.emplace_back(Polygon{*hull});
        geometry::visualization::Draw(shapes);
    } else {
        std::println("Convex hull failed: {}", hull.error());
    }

    //
    // после изучения графика - нажмите Enter чтобы продолжить выполнение и построить 3ий график
    //

    {
        std::vector<Point2D> points = {{0, 0}, {10, 0}, {5, 8}, {15, 5}, {2, 12}};

        //
        // Используйте список точек points или свой, чтобы
        // выполнить алгоритм триангуляции Делоне алгоритмом Боуэра-Ватсона
        //
        // После успешного завершения алгоритма - выведите результат для проверки
        // используя geometry::visualization::Draw
        //
        if (auto triangulation = triangulation::DelaunayTriangulation(points); triangulation.has_value()) {
            for (const auto &[idx, tri] : *triangulation | views::enumerate) {
                std::println("Triangulation result {}: {}", idx, tri);
            }
            geometry::visualization::Draw(std::span<const triangulation::DelaunayTriangle>{*triangulation});
        } else {
            std::println("Triangulation failed: {}", triangulation.error());
        }
    }
    return 0;
}
