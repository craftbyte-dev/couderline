#include "couderline/mtf.hpp"

#include <algorithm>
#include <cmath>

#include "couderline/error.hpp"
#include "couderline/units.hpp"

namespace cl {

namespace {
constexpr double pi = 3.14159265358979323846;
}

double circle_overlap(double a, double b, double d) {
    if (a <= 0 || b <= 0) {
        return 0;
    }
    if (d >= a + b) {
        return 0;
    }
    double small = std::min(a, b);
    if (d <= std::abs(a - b)) {
        return pi * small * small;
    }
    // the lens is two circular segments, one cut from each circle by the common chord
    double ca = std::clamp((d * d + a * a - b * b) / (2 * d * a), -1.0, 1.0);
    double cb = std::clamp((d * d + b * b - a * a) / (2 * d * b), -1.0, 1.0);
    double alpha = std::acos(ca);
    double beta = std::acos(cb);
    return a * a * (alpha - std::sin(2 * alpha) / 2) + b * b * (beta - std::sin(2 * beta) / 2);
}

double mtf(double frequency, double obstruction) {
    if (!(obstruction >= 0 && obstruction < 1)) {
        throw DesignError("an obstruction is a fraction of the aperture, below 1");
    }
    if (frequency <= 0) {
        return 1;
    }
    if (frequency >= 1) {
        return 0;
    }
    double e = obstruction;
    double d = 2 * frequency;
    // an annulus shifted over itself: the whole discs, less each disc over the other's hole,
    // with the two holes' own overlap given back
    double shared = circle_overlap(1, 1, d) - 2 * circle_overlap(1, e, d) + circle_overlap(e, e, d);
    return std::max(0.0, shared / (pi * (1 - e * e)));
}

double aberration_factor(double frequency, double rms) {
    if (rms < 0) {
        throw DesignError("a wavefront error cannot be less than nothing");
    }
    if (frequency <= 0 || frequency >= 1) {
        return 1;
    }
    double w = rms / 0.18;
    double u = frequency - 0.5;
    return std::max(0.0, 1 - w * w * (1 - 4 * u * u));
}

std::vector<MtfPoint> mtf_curve(double aperture, double wavelength, double obstruction, double rms,
                                int steps) {
    if (steps < 2 || steps > 200) {
        throw DesignError("an MTF curve takes from 2 to 200 steps");
    }
    if (!(aperture > 0) || !(wavelength > 0)) {
        throw DesignError("an aperture and a wavelength must be more than nothing");
    }
    // the cutoff is D/lambda cycles a radian
    double cutoff = aperture / (wavelength * 1e-6) * units::arcsecond;
    std::vector<MtfPoint> curve;
    for (int i = 0; i <= steps; ++i) {
        double f = static_cast<double>(i) / steps;
        double o = mtf(f, obstruction);
        curve.push_back({f, f * cutoff, mtf(f, 0), o, o * aberration_factor(f, rms)});
    }
    return curve;
}

}  // namespace cl
