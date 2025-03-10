#include "couderline/thermal.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {
namespace {

constexpr double pi = 3.14159265358979323846;

}  // namespace

Cooling cooling(const Mirror& m, double start, double within, double h) {
    m.check();
    if (!(start > 0) || !(within > 0) || !(h > 0)) {
        throw DesignError("a mirror warmer than the air, cooling to some way short of it");
    }
    const Glass& glass = cl::glass(m.glass);
    double r = m.radius() / 1000;
    double t = m.blank_thickness() / 1000;
    double volume = pi * r * r * t;
    double area = 2 * pi * r * r + 2 * pi * r * t;
    double capacity = glass.density * 1e6 * glass.heat * volume;
    double tau = capacity / (h * area);
    Cooling c;
    c.time_constant = tau / 60;
    c.minutes = within >= start ? 0 : c.time_constant * std::log(start / within);
    // the radius shrinks with the glass; the focus, half of it, moves by half as much
    c.focus_shift = glass.expansion * 1e-6 * m.focal * start;
    return c;
}

}  // namespace cl
