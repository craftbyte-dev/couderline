#include "couderline/startest.hpp"

#include <cmath>
#include <cstdio>

#include "couderline/error.hpp"
#include "couderline/tolerance.hpp"

namespace cl {

StarTest star_test(const Mirror& m, double waves, double wavelength) {
    m.check();
    if (!(waves >= 1 && waves <= 40)) {
        throw DesignError("a star test is made from 1 to 40 waves out of focus");
    }
    if (!(wavelength > 0)) {
        throw DesignError("a wavelength must be more than nothing");
    }
    double F = m.focal_ratio();
    StarTest t{};
    t.waves = waves;
    // a focus shift d puts d / (8 F^2) of defocus on the wavefront, peak to valley
    t.rack = 8 * waves * wavelength * 1e-6 * F * F;
    // the cone of light from the mirror's edge is D wide at the mirror, so d / F at the shift
    t.disc = t.rack / F;
    t.rings = static_cast<int>(std::round(waves));
    t.eyepiece = F;
    t.power = m.focal / t.eyepiece;
    return t;
}

std::string spherical_signature(const Mirror& m, double measured, double wavelength) {
    double dk = measured - m.conic;
    double error = conic_error(m, dk);
    if (error <= rayleigh * wavelength * 1e-6) {
        return "";
    }
    double waves = error / (wavelength * 1e-6);
    char amount[80];
    std::snprintf(amount, sizeof amount, "%.2f waves", waves);
    // a conic short of the one wanted leaves the edge focusing too far out: under corrected;
    // past it the edge focuses too close in: over corrected
    if (dk > 0) {
        return std::string("under corrected by ") + amount +
               ": inside focus the outer ring is bright and the edge hard, outside focus the "
               "disc is soft at its edge and the light gathers to the middle";
    }
    return std::string("over corrected by ") + amount +
           ": inside focus the disc is soft at its edge and the light gathers to the middle, "
           "outside focus the outer ring is bright and the edge hard";
}

}  // namespace cl
