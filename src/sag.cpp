#include "couderline/sag.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {

double best_sphere_curvature(const Mirror& m) {
    // the sphere whose sag at the edge matches the figure's: its sag differs from the centre's
    // sphere by a term in r^2 that takes the edge departure back to nothing
    double a = m.radius();
    double edge = m.sag(a);
    // a sphere of radius R has sag R - sqrt(R^2 - a^2) at the edge; solve for R
    return (edge * edge + a * a) / (2 * edge);
}

double from_best_sphere(const Mirror& m, double r) {
    Mirror best = m;
    best.conic = 0;
    best.focal = best_sphere_curvature(m) / 2;
    return best.sag(r) - m.sag(r);
}

std::vector<SagPoint> sag_table(const Mirror& m, int steps) {
    if (steps < 1 || steps > 200) {
        throw DesignError("a sag table takes from 1 to 200 steps");
    }
    Mirror sphere = m;
    sphere.conic = 0;
    std::vector<SagPoint> rows;
    rows.reserve(static_cast<std::size_t>(steps) + 1);
    for (int i = 0; i <= steps; ++i) {
        double r = m.radius() * i / steps;
        double s = m.sag(r);
        double c = sphere.sag(r);
        rows.push_back({r, s, c, c - s, from_best_sphere(m, r)});
    }
    return rows;
}

}  // namespace cl
