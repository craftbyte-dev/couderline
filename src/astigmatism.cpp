#include "couderline/astigmatism.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {

namespace {
// a pure astigmatism, A rho^2 cos 2 theta, of peak to valley 2A has an rms of 2A / (2 sqrt 6)
const double pv_to_rms = 1 / (2 * std::sqrt(6.0));
}  // namespace

double astigmatism_pv(const Mirror& m, double dr) {
    double R = m.curvature();
    // the surface is r^2/2R1 one way and r^2/2R2 across it: the half difference is the
    // astigmatism, a^2 dR / 4R^2 out at the edge either way, so 2x that peak to valley on the
    // surface and twice again on the wavefront
    return m.diameter * m.diameter * std::abs(dr) / (4 * R * R);
}

double astigmatism_tolerance(const Mirror& m, double wavelength) {
    m.check();
    if (!(wavelength > 0)) {
        throw DesignError("a wavelength must be more than nothing");
    }
    double R = m.curvature();
    return 0.25 * wavelength * 1e-6 * 4 * R * R / (m.diameter * m.diameter);
}

Astigmatism astigmatism(const Mirror& m, double difference, foucault::Source source,
                        std::optional<double> turned) {
    m.check();
    if (!std::isfinite(difference) || (turned && !std::isfinite(*turned))) {
        throw DesignError("a difference in the null is a number of millimetres");
    }
    // a fixed source moves its image twice as far as the knife: halve what it reads
    double scale = source == foucault::Source::fixed ? 0.5 : 1;
    Astigmatism a{};
    a.difference = difference * scale;
    a.pv = astigmatism_pv(m, a.difference);
    a.rms = a.pv * pv_to_rms;
    if (turned) {
        double t = *turned * scale;
        // read = mirror + stand; turned = stand - mirror
        a.mirror = (a.difference - t) / 2;
        a.stand = (a.difference + t) / 2;
    }
    return a;
}

}  // namespace cl
