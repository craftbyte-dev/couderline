#include "couderline/mask.hpp"

#include <cmath>
#include <cstdio>

#include "couderline/error.hpp"
#include "couderline/text.hpp"

namespace cl {
namespace {

constexpr double pi = 3.14159265358979323846;

std::string esc(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '&':
                out += "&amp;";
                break;
            case '<':
                out += "&lt;";
                break;
            case '>':
                out += "&gt;";
                break;
            case '"':
                out += "&quot;";
                break;
            default:
                out += c;
        }
    }
    return out;
}

}  // namespace

std::string window_path(double cx, double cy, double inner, double outer, double at,
                        double spread) {
    double a0 = (at - spread) * pi / 180;
    double a1 = (at + spread) * pi / 180;
    auto x = [&](double r, double a) { return cx + r * std::cos(a); };
    // the drawing's y runs down the page, so the angle is turned the other way
    auto y = [&](double r, double a) { return cy - r * std::sin(a); };
    char buf[400];
    std::snprintf(
        buf, sizeof buf,
        "M %.2f %.2f A %.2f %.2f 0 0 0 %.2f %.2f L %.2f %.2f A %.2f %.2f 0 0 1 %.2f %.2f Z",
        x(outer, a0), y(outer, a0), outer, outer, x(outer, a1), y(outer, a1), x(inner, a1),
        y(inner, a1), inner, inner, x(inner, a0), y(inner, a0));
    return buf;
}

std::string mask_svg(const Mirror& m, const std::vector<foucault::Zone>& zones, double spread,
                     const std::string& title) {
    m.check();
    if (zones.empty()) {
        throw DesignError("a screen has zones");
    }
    if (!(spread > 2 && spread < 45)) {
        throw DesignError("a window reaches 2 to 45 degrees either side of the line");
    }
    double margin = 15;
    double r = m.radius();
    double width = 2 * r + 2 * margin;
    double height = 2 * r + 2 * margin + 30;
    double cx = margin + r;
    double cy = margin + r;
    std::string out;
    char buf[300];
    std::snprintf(buf, sizeof buf,
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.1fmm\" height=\"%.1fmm\" "
                  "viewBox=\"0 0 %.1f %.1f\">\n",
                  width, height, width, height);
    out += buf;
    if (!title.empty()) {
        out += "<title>" + esc(title) + "</title>\n";
    }
    std::snprintf(buf, sizeof buf,
                  "<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"none\" stroke=\"#000\" "
                  "stroke-width=\"0.3\"/>\n",
                  cx, cy, r);
    out += buf;
    std::snprintf(buf, sizeof buf,
                  "<line x1=\"%.2f\" y1=\"%.2f\" x2=\"%.2f\" y2=\"%.2f\" stroke=\"#999\" "
                  "stroke-width=\"0.2\"/>\n",
                  cx - r, cy, cx + r, cy);
    out += buf;
    out += "<g fill=\"#000\">\n";
    for (std::size_t i = 0; i < zones.size(); ++i) {
        // a window each side of the centre on the horizontal line, the two the knife compares:
        // a zone is nulled when both darken together
        for (double side : {0.0, 180.0}) {
            out += "<path d=\"" +
                   window_path(cx, cy, zones[i].inner, zones[i].outer, side, spread) + "\"/>\n";
        }
    }
    out += "</g>\n<g font-family=\"sans-serif\" font-size=\"4\" text-anchor=\"middle\">\n";
    for (std::size_t i = 0; i < zones.size(); ++i) {
        double mid = zones[i].centre();
        double a = (spread + 6) * pi / 180;
        std::snprintf(buf, sizeof buf, "<text x=\"%.2f\" y=\"%.2f\">%zu</text>\n",
                      cx + mid * std::cos(a), cy - mid * std::sin(a), i + 1);
        out += buf;
    }
    out += "</g>\n";
    // a bar to check the print's scale against
    double bar = 2 * r >= 100 ? 100 : 50;
    std::snprintf(buf, sizeof buf,
                  "<rect x=\"%.2f\" y=\"%.2f\" width=\"%.0f\" height=\"2\" fill=\"#000\"/>\n"
                  "<text x=\"%.2f\" y=\"%.2f\" font-family=\"sans-serif\" font-size=\"4\">%.0f mm "
                  "when printed at its size</text>\n",
                  margin, height - 20, bar, margin, height - 10, bar);
    out += buf;
    out += "</svg>\n";
    return out;
}

}  // namespace cl
