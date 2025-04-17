#include "couderline/reduction.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "couderline/error.hpp"

namespace cl::foucault {
namespace {

constexpr double pi = 3.14159265358979323846;

/// The least squares line y = a + b x through points weighted by w.
std::pair<double, double> fit(const std::vector<double>& x, const std::vector<double>& y,
                              const std::vector<double>& w) {
    double sw = 0, sx = 0, sy = 0, sxx = 0, sxy = 0;
    for (std::size_t i = 0; i < x.size(); ++i) {
        sw += w[i];
        sx += w[i] * x[i];
        sy += w[i] * y[i];
        sxx += w[i] * x[i] * x[i];
        sxy += w[i] * x[i] * y[i];
    }
    double d = sw * sxx - sx * sx;
    if (!(std::abs(d) > 0)) {
        throw DesignError("the zones are too few or too alike to fit a figure to");
    }
    double b = (sw * sxy - sx * sy) / d;
    return {(sy - b * sx) / sw, b};
}

}  // namespace

Reduction reduce(const Mirror& m, const std::vector<Zone>& zones,
                 const std::vector<double>& measured, Source source, double wavelength) {
    m.check();
    if (zones.size() != measured.size()) {
        throw InputError(std::to_string(measured.size()) + " readings for " +
                         std::to_string(zones.size()) + " zones");
    }
    if (zones.size() < 3) {
        throw InputError("a figure takes readings of three zones at least");
    }
    if (!(wavelength > 0)) {
        throw InputError("a wavelength is more than nothing");
    }
    Reduction out;
    out.zones = zones;
    out.measured = measured;
    out.wavelength = wavelength;
    out.ideal = readings(m, zones, source);
    // a fixed source reads twice what a moving one does; gain brings a reading to a moving one's
    double gain = source == Source::moving ? 1 : 0.5;
    double R = m.curvature();

    std::vector<double> h, h2, area;
    for (const Zone& z : zones) {
        h.push_back(z.centre());
        h2.push_back(z.centre() * z.centre());
        area.push_back(z.outer * z.outer - z.inner * z.inner);
    }

    // the conic the readings fit: a moving source reads a - K h^2 / 2R
    auto [a, b] = fit(h2, measured, std::vector<double>(h.size(), 1));
    out.conic = -2 * R * b * gain;
    // and how well: the slope's standard error from the scatter about the line
    double mean = 0;
    for (double x : h2) {
        mean += x;
    }
    mean /= static_cast<double>(h2.size());
    double sxx = 0;
    double sse = 0;
    for (std::size_t i = 0; i < h2.size(); ++i) {
        sxx += (h2[i] - mean) * (h2[i] - mean);
        double res = measured[i] - a - b * h2[i];
        sse += res * res;
    }
    double se = std::sqrt(sse / static_cast<double>(h2.size() - 2) / sxx);
    out.conic_error = 2 * R * se * gain;

    // the surface: each zone's error of focus is a slope of -delta h / R^2, summed out from the
    // first zone by the trapezoid between zone centres
    std::vector<double> slope;
    for (std::size_t i = 0; i < zones.size(); ++i) {
        out.error.push_back(measured[i] - out.ideal[i]);
        slope.push_back(-out.error[i] * gain * h[i] / (R * R));
    }
    std::vector<double> w(zones.size(), 0);
    for (std::size_t i = 1; i < zones.size(); ++i) {
        w[i] = w[i - 1] + (slope[i] + slope[i - 1]) / 2 * (h[i] - h[i - 1]);
    }
    // refocus: the best a + b h^2 over the zones' areas comes off
    auto [p, q] = fit(h2, w, area);
    double total = 0;
    double sum2 = 0;
    for (std::size_t i = 0; i < w.size(); ++i) {
        out.surface.push_back(w[i] - p - q * h2[i]);
        total += area[i];
    }
    for (std::size_t i = 0; i < w.size(); ++i) {
        sum2 += area[i] * out.surface[i] * out.surface[i];
    }
    // the wavefront doubles the surface on reflection
    double waves = 2 / (wavelength * 1e-6);
    auto [lo, hi] = std::minmax_element(out.surface.begin(), out.surface.end());
    out.pv = (*hi - *lo) * waves;
    out.rms = std::sqrt(sum2 / total) * waves;
    out.strehl = std::exp(-std::pow(2 * pi * out.rms, 2));
    return out;
}

}  // namespace cl::foucault
