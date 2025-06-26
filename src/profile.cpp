#include "couderline/profile.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "couderline/error.hpp"

namespace cl::foucault {

std::vector<int> high_zones(const Reduction& r, double limit) {
    if (!(limit >= 0)) {
        throw DesignError("a limit of nothing or more");
    }
    std::vector<int> out;
    for (std::size_t i = 0; i < r.surface.size(); ++i) {
        if (r.surface[i] > limit) {
            out.push_back(static_cast<int>(i + 1));
        }
    }
    return out;
}

std::string profile_svg(const Reduction& r, double radius, int width, int height) {
    if (r.surface.empty() || !(radius > 0)) {
        throw DesignError("a profile needs zones on a mirror");
    }
    if (width < 120 || height < 80) {
        throw DesignError("a profile is drawn 120 by 80 pixels or more");
    }
    double band = r.wavelength / 8;
    double most = band;
    for (double s : r.surface) {
        most = std::max(most, std::abs(s * 1e6));
    }
    most *= 1.2;
    double left = 50, right = 15, top = 15, bottom = 35;
    double w = width - left - right;
    double h = height - top - bottom;
    auto x = [&](double rr) { return left + rr / radius * w; };
    auto y = [&](double nm) { return top + h / 2 - nm / most * (h / 2); };
    std::string out;
    char buf[300];
    std::snprintf(buf, sizeof buf,
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %d %d\" width=\"%d\" "
                  "height=\"%d\" font-family=\"sans-serif\" font-size=\"11\">\n",
                  width, height, width, height);
    out += buf;
    std::snprintf(buf, sizeof buf,
                  "<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"#e6f2e6\"/>\n",
                  left, y(band), w, y(-band) - y(band));
    out += buf;
    std::snprintf(buf, sizeof buf,
                  "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#888\"/>\n", left,
                  y(0), left + w, y(0));
    out += buf;
    out += "<polyline fill=\"none\" stroke=\"#a22\" stroke-width=\"2\" points=\"";
    for (std::size_t i = 0; i < r.surface.size(); ++i) {
        std::snprintf(buf, sizeof buf, "%s%.1f,%.1f", i ? " " : "", x(r.zones[i].centre()),
                      y(r.surface[i] * 1e6));
        out += buf;
    }
    out += "\"/>\n";
    for (std::size_t i = 0; i < r.surface.size(); ++i) {
        std::snprintf(buf, sizeof buf, "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"3\" fill=\"#a22\"/>\n",
                      x(r.zones[i].centre()), y(r.surface[i] * 1e6));
        out += buf;
    }
    std::snprintf(buf, sizeof buf,
                  "<text x=\"%.1f\" y=\"%.1f\">+%.0f nm</text>\n<text x=\"%.1f\" y=\"%.1f\">-%.0f "
                  "nm</text>\n",
                  4.0, y(band) + 4, band, 4.0, y(-band) + 4, band);
    out += buf;
    std::snprintf(buf, sizeof buf,
                  "<text x=\"%.1f\" y=\"%d\">centre</text>\n<text x=\"%.1f\" y=\"%d\" "
                  "text-anchor=\"end\">edge, %.0f mm</text>\n",
                  left, height - 12, left + w, height - 12, radius);
    out += buf;
    out += "</svg>\n";
    return out;
}

std::string profile_csv(const Reduction& r, double wavelength, double limit) {
    if (!(wavelength > 0)) {
        throw DesignError("a wavelength must be more than nothing");
    }
    auto high = high_zones(r, limit);
    std::string out = "zone,middle_mm,measured_mm,wanted_mm,surface_nm,wavefront_waves,high\n";
    char buf[200];
    for (std::size_t i = 0; i < r.zones.size(); ++i) {
        bool is_high = std::find(high.begin(), high.end(), static_cast<int>(i + 1)) != high.end();
        // the wavefront is twice the surface
        std::snprintf(buf, sizeof buf, "%zu,%.2f,%.4f,%.4f,%.1f,%.4f,%s\n", i + 1,
                      r.zones[i].centre(), r.measured[i], r.ideal[i], r.surface[i] * 1e6,
                      2 * r.surface[i] * 1e6 / wavelength, is_high ? "yes" : "no");
        out += buf;
    }
    return out;
}

}  // namespace cl::foucault
