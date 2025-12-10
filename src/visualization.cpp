#include "visualization.hpp"
#include "geometry.hpp"

#include <matplot/matplot.h>
#include <filesystem>
#include <format>
#include <print>
#include <string>

namespace geometry::visualization {

template <class... Ts>
struct Multilambda : Ts... {
    using Ts::operator()...;
};

namespace {
std::string NextFilename() {
    static bool cleaned = false;
    static int plot_index = 0;
    if (!cleaned) {
        cleaned = true;
        for (const auto &entry : std::filesystem::directory_iterator(std::filesystem::current_path())) {
            if (!entry.is_regular_file())
                continue;
            const auto filename = entry.path().filename().string();
            if (entry.path().extension() == ".png" && filename.starts_with("plot_")) {
                std::filesystem::remove(entry.path());
            }
        }
    }
    ++plot_index;
    return std::format("plot_{}.png", plot_index);
}
}  // namespace

auto DrawConfig()
{
    using namespace geometry;
    using namespace matplot;

    // Disable gnuplot warnings
    auto f = figure(false);
    f->backend()->run_command("unset warnings");
    f->ioff();
    f->size(900, 900);

    hold(on);     // Multiple plots mode
    axis(equal);  // Squre view
    grid(on);     // Enable grid by default
    return f;
}

void Draw(std::span<geometry::Shape> shapes) {
    using namespace geometry;
    using namespace matplot;
    const auto& fh = DrawConfig();
    for (const auto &[index, shape] : std::ranges::views::enumerate(shapes)) {
        /**
         * @brief Для каждой фигуры примените `std::visit` с помощью мульти-лямбдs (Multilambda),
         *    которая обрабатывает каждый возможный тип фигуры отдельно.
         *    Внутри каждой лямбды:
         *    - Вызовите метод `.Lines()` у фигуры — он возвращает структуру с двумя векторами:
         *      `.x` и `.y`, содержащими координаты точек для отрисовки.
         *    - Передайте эти координаты в функцию `plot(lines.x, lines.y)`.
         *    - Настройте внешний вид линии: установите толщину `.line_width(2)` и задайте цвет `.color()`:
         *        • Line      → "yellow"
         *        • Triangle  → "blue"
         *        • Rectangle → "green"
         *        • RegularPolygon → "magenta"
         *        • Circle    → "red"
         *        • Polygon   → "cyan"
         * 
         */

        std::visit(Multilambda{[](const Line &line) {
                                   const auto lines = line.Lines();
                                   plot(lines.x, lines.y)->line_width(2).color("yellow");
                               },
                               [](const Triangle &triangle) {
                                   const auto lines = triangle.Lines();
                                   plot(lines.x, lines.y)->line_width(2).color("blue");
                               },
                               [](const Rectangle &rectangle) {
                                   const auto lines = rectangle.Lines();
                                   plot(lines.x, lines.y)->line_width(2).color("green");
                               },
                               [](RegularPolygon &polygon) {
                                   const auto lines = polygon.Lines();
                                   plot(lines.x, lines.y)->line_width(2).color("magenta");
                               },
                               [](const Circle &circle) {
                                   const auto lines = circle.Lines();
                                   plot(lines.x, lines.y)->line_width(2).color("red");
                               },
                               [](const Polygon &polygon) {
                                   const auto lines = polygon.Lines();
                                   plot(lines.x, lines.y)->line_width(2).color("cyan");
                               }},
                   shape);
        // Add shape number
        const auto center = std::visit([](auto &&s) { return s.Center(); }, shape);
        auto t = text(center.x, center.y, std::to_string(index));
        t->font_size(14);
        t->color("black");
    }

    const auto filename = NextFilename();
    fh->save(filename);
    std::println("Saved plot to {}", filename);
}

void Draw(std::span<const geometry::triangulation::DelaunayTriangle> triangles) {
    using namespace geometry;
    using namespace matplot;
    
    const auto& fh = DrawConfig();

    for (const auto &[index, d_triangle] : std::ranges::views::enumerate(triangles)) {
        const geometry::Triangle tri{d_triangle.a, d_triangle.b, d_triangle.c};
        const auto lines = tri.Lines();
        plot(lines.x, lines.y)->line_width(2).color("cyan");

        // Add triangle number
        const auto center = tri.Center();
        auto t = text(center.x, center.y, std::to_string(index));
        t->font_size(14);
        t->color("black");
    }

    const auto filename = NextFilename();
    fh->save(filename);
    std::println("Saved plot to {}", filename);
}

}  // namespace geometry::visualization
