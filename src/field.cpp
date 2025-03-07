#include "couderline/field.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {
namespace {

constexpr double arcmin_per_rad = 3437.7467707849396;

}  // namespace

double coma_length(const Mirror& m, double r) {
    m.check();
    if (!(r >= 0)) {
        throw DesignError("a distance in the field is nothing or more");
    }
    double F = m.focal_ratio();
    // theta = r / f, so the length 3 theta f / 16 F^2 is 3 r / 16 F^2
    return 3 * r / (16 * F * F);
}

Field field(const Mirror& m, double wavelength) {
    m.check();
    if (!(wavelength > 300 && wavelength < 1200)) {
        throw DesignError("a wavelength the eye or a camera sees, 300 to 1200 nm");
    }
    double lambda = wavelength * 1e-6;
    double F = m.focal_ratio();
    Field f;
    double airy = 2.44 * lambda * F;
    // 3 r / 16 F^2 = airy, for the radius r
    double radius = airy * 16 * F * F / 3;
    f.coma_free = 2 * radius;
    f.coma_free_arcmin = f.coma_free / m.focal * arcmin_per_rad;
    f.depth_of_focus = 2 * lambda * F * F;
    // the curved focus stands r^2 / 2f off a flat one; within the depth of focus while
    // r^2 / 2f <= depth
    f.flat = 2 * std::sqrt(2 * m.focal * f.depth_of_focus);
    return f;
}

}  // namespace cl
