#include "couderline/mirror.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>

#include "couderline/error.hpp"

namespace cl {
namespace {

constexpr double pi = 3.14159265358979323846;

std::string lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

}  // namespace

const std::vector<Glass>& glasses() {
    static const std::vector<Glass> all = {
        {"plate", 2.52, 8.6, 0.51, 72, 0.22, 0.84},
        {"pyrex", 2.23, 3.25, 0.66, 63, 0.20, 0.75},
        {"borofloat", 2.22, 3.25, 0.62, 64, 0.20, 0.83},
        {"bk7", 2.51, 7.1, 0.52, 82, 0.21, 0.86},
        {"quartz", 2.20, 0.55, 0.85, 72, 0.17, 0.74},
        {"zerodur", 2.53, 0.05, 0.72, 90, 0.24, 0.80},
    };
    return all;
}

const Glass& glass(std::string_view name) {
    std::string want = lower(name);
    for (const Glass& g : glasses()) {
        if (g.name == want) {
            return g;
        }
    }
    std::string known;
    for (const Glass& g : glasses()) {
        known += (known.empty() ? "" : ", ") + g.name;
    }
    throw InputError("no glass \"" + std::string(name) + "\"; there are " + known);
}

void Mirror::check() const {
    if (!(diameter > 0) || !std::isfinite(diameter)) {
        throw DesignError("a mirror needs a diameter");
    }
    if (!(focal >= diameter) || !std::isfinite(focal)) {
        throw DesignError("a focal length shorter than the diameter is faster than f/1");
    }
    if (thickness < 0 || !std::isfinite(thickness)) {
        throw DesignError("a blank's thickness is more than nothing");
    }
    if (!std::isfinite(conic)) {
        throw DesignError("a conic constant is a number, -1 for a paraboloid");
    }
    cl::glass(this->glass);
}

double Mirror::sag(double r) const {
    double R = curvature();
    double under = 1 - (1 + conic) * r * r / (R * R);
    if (under < 0) {
        throw DesignError("that conic has no surface out at that radius");
    }
    return r * r / (R * (1 + std::sqrt(under)));
}

double Mirror::sagitta() const {
    double R = curvature();
    double r = radius();
    return R - std::sqrt(R * R - r * r);
}

double Mirror::departure(double r) const {
    Mirror sphere = *this;
    sphere.conic = 0;
    return sphere.sag(r) - sag(r);
}

double Mirror::best_sphere_departure() const {
    // the departure from a sphere through the centre goes as r^4; take off the best-fitting
    // change of curvature, a term in r^2, and what is left is largest at r = 0.707 of the edge,
    // a quarter of what it was at the edge
    return departure(radius()) / 4;
}

double Mirror::weight() const {
    double t = blank_thickness();
    double volume = pi * radius() * radius() * t;
    // the curve's glass: a spherical cap of the sagitta
    double h = sagitta();
    double cap = pi * h * h * (3 * curvature() - h) / 3;
    return (volume - cap) * cl::glass(this->glass).density / 1e6;
}

}  // namespace cl
