#include "shape_utils.hpp"
#include "queries.hpp"
#include <algorithm>
#include <functional>

namespace geometry::utils {
// Разбивает строку на слова (по пробелам), игнорируя лишние пробелы
std::vector<std::string_view> SplitIntoWords(std::string_view s) {
    std::vector<std::string_view> words;
    size_t start = 0;
    size_t end = 0;

    while (start < s.size()) {
        // Пропускаем пробелы
        while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])))
            ++start;
        if (start >= s.size())
            break;
        end = start;
        while (end < s.size() && !std::isspace(static_cast<unsigned char>(s[end])))
            ++end;
        words.push_back(s.substr(start, end - start));
        start = end;
    }
    return words;
}

// Безопасный парсинг строки в double (без исключений)
std::optional<double> ParseDouble(std::string_view s) {
    double value = 0.0;
    auto result = std::from_chars(s.data(), s.data() + s.size(), value);
    if (result.ec == std::errc{} && result.ptr == s.data() + s.size()) {
        return value;
    }
    return std::nullopt;
}

// Парсит строку в вектор double
std::optional<std::vector<double>> ParseDoubles(std::string_view s) {
    if (s.empty())
        return std::nullopt;
    auto tokens = SplitIntoWords(s);
    if (tokens.empty())
        return std::nullopt;

    std::vector<double> result;
    result.reserve(tokens.size());

    for (auto token : tokens) {
        auto num = ParseDouble(token);
        if (!num.has_value()) {
            return std::nullopt;
        }
        result.push_back(*num);
    }
    return result;
}

// Проверяет размер вектора и возвращает его, если совпадает
std::optional<std::vector<double>> RequireSize(const std::vector<double> &v, size_t expected) {
    return (v.size() == expected) ? std::make_optional(v) : std::nullopt;
}

// Проверяет, что значение > 0
std::optional<double> RequirePositive(double x) { return (x > 0) ? std::make_optional(x) : std::nullopt; }

// Проверяет, что double представляет целое число >= min_value
std::optional<int> RequireIntegerAtLeast(double d, int min_value) {
    int i = static_cast<int>(d);
    if (static_cast<double>(i) == d && i >= min_value) {
        return i;
    }
    return std::nullopt;
}

// Конструкторы фигур

template <typename T>
std::optional<T> createFirstOptValue(bool cond, T value) {
    return cond ? std::optional<T>{std::move(value)} : std::nullopt;
}

/**
    @brief Создаёт круг из параметров
    @note Пример того как могла бы выглядеть эта функция:
        if (v.size() != 3) return std::nullopt;
        if (v[2] <= 0) return std::nullopt; // радиус должен быть > 0
        return Circle{{v[0], v[1]}, v[2]};
*/
std::optional<Shape> MakeCircle(const std::vector<double> &v) {
    return createFirstOptValue(v.size() == 3, std::cref(v))
        .and_then([](auto ref) -> std::optional<Circle> {
            const auto &v = ref.get();
            if (v[2] <= 0)
                return std::nullopt;
            return Circle{{v[0], v[1]}, v[2]};
        })
        .transform([](Circle c) -> Shape { return Shape{std::move(c)}; });
}

/**
    @brief Создаёт линию из параметров
    @note Пример того как могла бы выглядеть эта функция:
        if (v.size() != 4) return std::nullopt;
        return Line{{v[0], v[1]}, {v[2], v[3]}};
*/
std::optional<Shape> MakeLine(const std::vector<double> &v) {
    return createFirstOptValue(v.size() == 4, std::cref(v))
        .and_then([](auto ref) -> std::optional<Line> {
            const auto &v = ref.get();
            return Line{{v[0], v[1]}, {v[2], v[3]}};
        })
        .transform([](Line c) -> Shape { return Shape{std::move(c)}; });
}

/**
    @brief Создаёт треугольник из параметров
    @note Пример того как могла бы выглядеть эта функция:
        if (v.size() != 6) return std::nullopt;
        return Triangle{{v[0], v[1]}, {v[2], v[3]}, {v[4], v[5]}};
*/
std::optional<Shape> MakeTriangle(const std::vector<double> &v) {
    return createFirstOptValue(v.size() == 6, std::cref(v))
        .and_then([](auto ref) -> std::optional<Triangle> {
            const auto &v = ref.get();
            return Triangle{{v[0], v[1]}, {v[2], v[3]}, {v[4], v[5]}};
        })
        .transform([](Triangle c) -> Shape { return Shape{std::move(c)}; });
}

/**
    @brief Создаёт прямоугольник из параметров
    @note Пример того как могла бы выглядеть эта функция:
        if (v.size() != 4) return std::nullopt;
        if (v[2] <= 0 || v[3] <= 0) return std::nullopt; // ширина/высота > 0
        return Rectangle{{v[0], v[1]}, v[2], v[3]};
*/
std::optional<Shape> MakeRectangle(const std::vector<double> &v) {
    return createFirstOptValue(v.size() == 4, std::cref(v))
        .and_then([](auto ref) -> std::optional<Rectangle> {
            const auto &v = ref.get();
            if (v[2] <= 0 || v[3] <= 0)
                return std::nullopt;
            return Rectangle{{v[0], v[1]}, v[2], v[3]};
        })
        .transform([](Rectangle c) -> Shape { return Shape{std::move(c)}; });
}

std::optional<double> parse_double(std::string_view sv) {
    double value{};
    const char *first = sv.data();
    const char *last = sv.data() + sv.size();
    auto [ptr, ec] = std::from_chars(first, last, value);
    if (ec != std::errc{} || ptr != last)
        return std::nullopt;
    return value;
}

/**
    @brief Создаёт правильный многоугольник из параметров
    @note Пример того как могла бы выглядеть эта функция:
        if (v.size() != 4) return std::nullopt;
        if (v[2] <= 0) return std::nullopt; // радиус > 0
        auto sides_opt = parse_double(std::to_string(v[3])); // v[3] — double, но sides — целое
        if (!sides_opt.has_value()) return std::nullopt;
        int sides = static_cast<int>(v[3]);
        if (sides != v[3] || sides < 3) return std::nullopt; // должно быть целым и >=3
        return RegularPolygon{{v[0], v[1]}, v[2], sides};
*/
std::optional<Shape> MakePolygon(const std::vector<double> &v) {
    return createFirstOptValue(v.size() == 4, std::monostate{})
        .and_then([&v](std::monostate) -> std::optional<std::monostate> {
            return (v[2] > 0) ? std::optional<std::monostate>{std::monostate{}} : std::nullopt;
        })
        .and_then([&v](std::monostate) { return parse_double(std::to_string(v[3])); })
        .transform([](double value) {
            int sides = static_cast<int>(value);
            return std::make_pair(value, sides);
        })
        .and_then([](auto value_sides) -> std::optional<int> {
            auto [value, sides] = value_sides;
            if (sides < 3 || static_cast<double>(sides) != value)
                return std::nullopt;
            return std::optional<int>{sides};
        })
        .transform([&v](int sides) -> Shape {
            RegularPolygon poly{{v[0], v[1]}, v[2], sides};
            return Shape{std::move(poly)};
        });
}

// Парсинг одной фигуры
std::optional<Shape> ParseSingleShape(std::string_view token) {
    auto parts = SplitIntoWords(token);
    if (parts.empty())
        return std::nullopt;

    std::string_view type = parts[0];
    std::string param_str;
    for (auto i : std::views::iota(1u, parts.size())) {
        if (!param_str.empty())
            param_str += ' ';
        param_str += std::string(parts[i]);
    }

    // Выбираем конструктор по имени
    auto get_maker =
        [](std::string_view t) -> std::optional<std::function<std::optional<Shape>(const std::vector<double> &)>> {
        if (t == "circle")
            return MakeCircle;
        if (t == "line")
            return MakeLine;
        if (t == "triangle")
            return MakeTriangle;
        if (t == "rectangle")
            return MakeRectangle;
        if (t == "polygon")
            return MakePolygon;
        return std::nullopt;
    };

    // Обратите внимание на код ниже
    return get_maker(type).and_then([&](auto maker) { return ParseDoubles(param_str).and_then(maker); });
}

std::vector<Shape> ParseShapes(std::string_view input) {
    std::vector<Shape> result;

    // Разделяем по ';'
    size_t start = 0;
    size_t end = 0;
    while (start < input.size()) {
        end = input.find(';', start);
        if (end == std::string_view::npos)
            end = input.size();

        std::string_view token = input.substr(start, end - start);
        // Убираем пробелы по краям
        while (!token.empty() && std::isspace(static_cast<unsigned char>(token.front())))
            token.remove_prefix(1);
        while (!token.empty() && std::isspace(static_cast<unsigned char>(token.back())))
            token.remove_suffix(1);

        if (!token.empty()) {
            auto shape_opt = ParseSingleShape(token);
            if (shape_opt.has_value()) {
                result.push_back(*shape_opt);
            }
        }

        start = end + 1;
    }

    return result;
}

std::vector<std::pair<Shape, Shape>> FindAllCollisions(std::span<const Shape> shapes) {
    std::vector<std::pair<Shape, Shape>> collisions;
    using namespace geometry::queries;
    auto pairs = shapes | std::views::enumerate | std::views::transform([&](auto indexed) {
                     auto [i, a] = indexed;

                     return std::views::iota(i + 1, (long long)shapes.size()) |
                            std::views::transform([&, a](long long j) { return std::pair{a, shapes[j]}; });
                 }) |
                 std::views::join;

    std::ranges::for_each(pairs, [&](auto const &p) {
        auto const &[a, b] = p;
        if (BoundingBoxesOverlap(a, b))
            collisions.emplace_back(a, b);
    });

    return collisions;
}

std::optional<Shape> FindHighestShape(std::span<const Shape> shapes) {
    using namespace geometry::queries;
    if (shapes.empty())
        return std::nullopt;
    return *std::ranges::max_element(shapes, std::ranges::less{}, [](auto const &s) { return GetHeight(s); });
}
}  // namespace geometry::utils
