#include "couderline/measure.hpp"

#include <cmath>
#include <string>

#include "couderline/error.hpp"

namespace cl {

namespace {

void positive(double v, const char* what) {
    if (!(v > 0) || !std::isfinite(v)) {
        throw DesignError(std::string(what) + " must be more than nothing");
    }
}

double edge_sagitta(double curvature, double r) {
    if (curvature <= r) {
        throw DesignError("that curve is too deep to reach the mirror's edge");
    }
    return curvature - std::sqrt(curvature * curvature - r * r);
}

}  // namespace

Measured from_tape(double distance, double to) {
    positive(distance, "the distance to the null");
    if (to < 0) {
        throw DesignError("a reading cannot be good to less than nothing");
    }
    return {distance, to};
}

Measured from_conjugates(double source, double image, double to) {
    positive(source, "the distance to the source");
    positive(image, "the distance to the image");
    if (to < 0) {
        throw DesignError("a reading cannot be good to less than nothing");
    }
    double sum = source + image;
    double f = source * image / sum;
    // each distance moves the focal length by its partial derivative; the two errors are
    // independent, so they add in quadrature
    double du = image * image / (sum * sum);
    double dv = source * source / (sum * sum);
    double df = to * std::sqrt(du * du + dv * dv);
    return {2 * f, 2 * df};
}

Measured from_sun(double image, double to) {
    positive(image, "the sun's image");
    if (to < 0) {
        throw DesignError("a reading cannot be good to less than nothing");
    }
    double f = image / sun_diameter;
    // the reading's own error and the sun's change through the year, taken together
    double df = std::hypot(to / sun_diameter, f * sun_spread);
    return {2 * f, 2 * df};
}

double sagitta_to_go(const Mirror& m, double curvature) {
    positive(curvature, "a radius of curvature");
    return edge_sagitta(m.curvature(), m.radius()) - edge_sagitta(curvature, m.radius());
}

}  // namespace cl
