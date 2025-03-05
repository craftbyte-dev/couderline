#include "couderline/performance.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {
namespace {

constexpr double arcsec_per_rad = 206264.80624709636;

}  // namespace

Performance performance(const Mirror& m, double obstruction, double wavelength) {
    m.check();
    if (!(obstruction >= 0 && obstruction < 0.6)) {
        throw DesignError("an obstruction is a share of the aperture under 0.6");
    }
    if (!(wavelength > 300 && wavelength < 1200)) {
        throw DesignError("a wavelength the eye or a camera sees, 300 to 1200 nm");
    }
    double lambda = wavelength * 1e-6;
    double D = m.diameter;
    Performance p;
    p.dawes = 116 / D;
    p.rayleigh = 1.22 * lambda / D * arcsec_per_rad;
    p.sparrow = 0.947 * lambda / D * arcsec_per_rad;
    // the obstruction takes its share of the light too
    p.light_grasp = (D / 7) * (D / 7) * (1 - obstruction * obstruction);
    // 7.7 plus five magnitudes for each tenfold of aperture in centimetres, less what the
    // obstruction takes
    p.limiting_magnitude =
        7.7 + 5 * std::log10(D / 10) + 2.5 * std::log10(1 - obstruction * obstruction);
    p.airy_radius = 1.22 * lambda * m.focal_ratio();
    double e2 = obstruction * obstruction;
    p.peak = (1 - e2) * (1 - e2);
    p.contrast_aperture = D * (1 - obstruction);
    return p;
}

}  // namespace cl
