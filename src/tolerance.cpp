#include "couderline/tolerance.hpp"

#include <cmath>
#include <cstdio>

#include "couderline/error.hpp"

namespace cl {

std::string source_hint(const Mirror& m, const foucault::Reduction& r, foucault::Source source,
                        double slack) {
    double want = m.conic;
    if (std::abs(want) < 0.2 || std::abs(r.conic - want) < 3 * slack) {
        return "";
    }
    bool moving = source == foucault::Source::moving;
    double twice = 2 * want;
    double half = want / 2;
    if (moving && std::abs(r.conic - twice) <= slack) {
        return "a conic twice the one wanted: were these readings taken with a fixed source?";
    }
    if (!moving && std::abs(r.conic - half) <= slack) {
        return "a conic half the one wanted: were these readings taken with a moving source?";
    }
    return "";
}

double conic_error(const Mirror& m, double dk) {
    m.check();
    double F = m.focal_ratio();
    return std::abs(dk) * m.diameter / (2048 * F * F * F);
}

double conic_tolerance(const Mirror& m, double waves, double wavelength) {
    if (!(waves > 0) || !(wavelength > 0)) {
        throw DesignError("a tolerance is some part of a wave");
    }
    return waves * wavelength * 1e-6 / conic_error(m, 1);
}

bool sphere_will_do(const Mirror& m, double wavelength) {
    double from_sphere = std::abs(m.conic);
    return from_sphere <= conic_tolerance(m, rayleigh, wavelength);
}

double zone_tolerance(const Mirror& m, double h, double wavelength, foucault::Source source) {
    m.check();
    if (!(h > 0) || h > m.radius() * 1.0000001) {
        throw DesignError("a zone is on the mirror, away from its centre");
    }
    double airy = 1.22 * wavelength * 1e-6 * m.focal_ratio();
    // a moving source's error of focus delta sends the zone's rays delta h / R across the focus
    double moving = airy * m.curvature() / h;
    return source == foucault::Source::moving ? moving : 2 * moving;
}

namespace {

/// A figure to two places with no negative zero, which a fit to a sphere would otherwise print.
double shown(double v) {
    return std::abs(v) < 0.005 ? 0.0 : v;
}

}  // namespace

Verdict judge(const Mirror& m, const foucault::Reduction& r, foucault::Source source) {
    Verdict v;
    v.rayleigh = r.pv <= rayleigh;
    v.marechal = r.rms <= marechal;
    // the error of focus is measured from the best focus, so the readings' mean error comes off
    double mean = 0;
    for (double e : r.error) {
        mean += e;
    }
    mean /= static_cast<double>(r.error.size());
    for (std::size_t i = 0; i < r.zones.size(); ++i) {
        double h = r.zones[i].centre();
        if (h > 0 && std::abs(r.error[i] - mean) > zone_tolerance(m, h, r.wavelength, source)) {
            v.zones_out.push_back(static_cast<int>(i + 1));
        }
    }
    char buf[160];
    if (3 * r.conic_error > conic_tolerance(m, rayleigh, r.wavelength)) {
        // three standard errors span the whole tolerance: the readings cannot say which way to go
        v.advice =
            "the readings scatter too much to judge the conic by: read each zone three "
            "times or more";
    } else if (v.rayleigh && v.marechal && v.zones_out.empty()) {
        v.advice = "within every tolerance: it is finished, and ready to be coated";
    } else if (r.conic > m.conic + 0.05) {
        std::snprintf(buf, sizeof buf,
                      "undercorrected, a conic of %.2f where %.2f is wanted: deepen the centre",
                      shown(r.conic), shown(m.conic));
        v.advice = buf;
    } else if (r.conic < m.conic - 0.05) {
        std::snprintf(buf, sizeof buf,
                      "overcorrected, a conic of %.2f where %.2f is wanted: work the edge back",
                      shown(r.conic), shown(m.conic));
        v.advice = buf;
    } else {
        v.advice = "the conic is right but a zone is out: smooth it with short strokes";
    }
    return v;
}

}  // namespace cl
