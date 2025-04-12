#include "couderline/cell.hpp"

#include <cmath>
#include <cstdio>

#include "couderline/error.hpp"

namespace cl {
namespace {

constexpr double pi = 3.14159265358979323846;
constexpr double g = 9.80665;

/// `count` points evenly on a ring of a radius, the first at an angle.
void ring(std::vector<Point>& out, int count, double radius, double start) {
    for (int k = 0; k < count; ++k) {
        double a = start + 2 * pi * k / count;
        out.push_back({radius * std::cos(a), radius * std::sin(a)});
    }
}

}  // namespace

double edge_sag(const Mirror& m) {
    m.check();
    const Glass& glass = cl::glass(m.glass);
    double nu = glass.poisson;
    double a = m.radius() / 1000;
    double t = m.blank_thickness() / 1000;
    double rho = glass.density * 1000;
    double E = glass.modulus * 1e9;
    double metres = 3.0 / 16 * (1 - nu) * (5 + nu) * rho * g * std::pow(a, 4) / (E * t * t);
    return metres * 1000;
}

double edge_figure_error(const Mirror& m) {
    double nu = cl::glass(m.glass).poisson;
    // the sag's shape is 1 - 2(3 + nu)/(5 + nu) rho^2 + (1 + nu)/(5 + nu) rho^4; after the best
    // refocus a term in rho^4 leaves a quarter of itself peak to valley
    return edge_sag(m) * (1 + nu) / (5 + nu) / 4;
}

Cell cell_for(const Mirror& m) {
    m.check();
    double inches = m.diameter / 25.4;
    bool thin = m.aspect() > 7;
    int sizes[] = {3, 9, 18, 27};
    int k = inches <= 8 ? 0 : inches <= 16 ? 1 : inches <= 24 ? 2 : 3;
    if (thin && k < 3) {
        ++k;
    }
    Cell c;
    c.points = sizes[k];
    c.layout = cell_layout(m, c.points);
    c.reason = std::string(thin ? "a thin " : "a ") +
               std::to_string(static_cast<int>(inches + 0.5)) + " inch mirror usually rests on " +
               std::to_string(c.points) + " points";
    return c;
}

std::vector<Point> cell_layout(const Mirror& m, int points) {
    m.check();
    double r = m.radius();
    std::vector<Point> out;
    switch (points) {
        case 3:
            ring(out, 3, 0.7 * r, pi / 2);
            break;
        case 9:
            ring(out, 3, 0.38 * r, pi / 2);
            ring(out, 6, 0.82 * r, pi / 2);
            break;
        case 18:
            ring(out, 6, 0.42 * r, pi / 2);
            ring(out, 12, 0.86 * r, pi / 2);
            break;
        case 27:
            ring(out, 9, 0.45 * r, pi / 2);
            ring(out, 18, 0.87 * r, pi / 2);
            break;
        default:
            throw DesignError("a cell here has 3, 9, 18 or 27 points");
    }
    return out;
}

std::string cell_svg(const Mirror& m, const std::vector<Point>& points) {
    m.check();
    double margin = 10;
    double r = m.radius();
    double size = 2 * (r + margin);
    double c = r + margin;
    std::string out;
    char buf[240];
    std::snprintf(buf, sizeof buf,
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.1fmm\" height=\"%.1fmm\" "
                  "viewBox=\"0 0 %.1f %.1f\">\n",
                  size, size, size, size);
    out += buf;
    std::snprintf(buf, sizeof buf,
                  "<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"none\" stroke=\"#000\" "
                  "stroke-width=\"0.3\"/>\n",
                  c, c, r);
    out += buf;
    out += "<g fill=\"#b33\">\n";
    for (const Point& p : points) {
        std::snprintf(buf, sizeof buf, "<circle cx=\"%.2f\" cy=\"%.2f\" r=\"2\"/>\n", c + p.x,
                      c - p.y);
        out += buf;
    }
    out += "</g>\n</svg>\n";
    return out;
}

}  // namespace cl
