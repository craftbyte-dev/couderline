#include "couderline/spherometer.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {
namespace {

/// The radius of the sphere through the feet's centres and the gauge's tip.
double through(double span, double depth) {
    if (!(depth > 0) || !std::isfinite(depth)) {
        throw DesignError("a spherometer reading on a curve is more than nothing");
    }
    return (span * span + depth * depth) / (2 * depth);
}

}  // namespace

void Spherometer::check() const {
    if (!(span > 0) || !std::isfinite(span)) {
        throw DesignError("a spherometer's feet stand some way from its gauge");
    }
    if (!(ball >= 0) || !(ball < span)) {
        throw DesignError("a ball foot is smaller than the spherometer");
    }
}

double Spherometer::concave(double depth) const {
    check();
    return through(span, depth) + ball;
}

double Spherometer::convex(double depth) const {
    check();
    // the sphere through the feet is never smaller than the span, and a ball foot is smaller
    // than the span, so what is left is always a curve
    return through(span, depth) - ball;
}

double Spherometer::reading(double curvature) const {
    check();
    double r = curvature - ball;
    if (!(r > span)) {
        throw DesignError("a curve that tight does not reach the spherometer's feet");
    }
    return r - std::sqrt(r * r - span * span);
}

double Spherometer::uncertainty(double depth, double resolution) const {
    check();
    // d/dh of (a^2 + h^2) / 2h is (h^2 - a^2) / 2h^2
    double slope = (depth * depth - span * span) / (2 * depth * depth);
    return std::abs(slope) * resolution;
}

}  // namespace cl
