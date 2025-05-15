#include "couderline/drawing.hpp"

#include <cstdio>

#include "couderline/error.hpp"

namespace cl {

std::string side_view_svg(const Mirror& m, const Tube& t, const TubeParts& parts) {
    m.check();
    if (!(t.length > 0) || !(t.inside > m.diameter)) {
        throw DesignError("a tube longer than nothing and wider than its mirror");
    }
    double margin = 20;
    // the tube lies along x, its axis at y = 0; the focuser stands up off the top
    double above = t.outside / 2 + parts.focuser + parts.in_travel + 10;
    double width = t.length + 2 * margin;
    double height = above + t.outside / 2 + 2 * margin;
    double ox = margin;
    double oy = margin + above;
    auto X = [&](double x) { return ox + x; };
    auto Y = [&](double y) { return oy - y; };
    std::string out;
    char buf[400];
    std::snprintf(buf, sizeof buf,
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.1fmm\" height=\"%.1fmm\" "
                  "viewBox=\"0 0 %.1f %.1f\" fill=\"none\" stroke=\"#222\" stroke-width=\"0.8\">\n",
                  width, height, width, height);
    out += buf;
    // the tube
    std::snprintf(buf, sizeof buf, "<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\"/>\n",
                  X(0), Y(t.outside / 2), t.length, t.outside);
    out += buf;
    // the mirror's face, the cell behind it
    double face = parts.cell;
    std::snprintf(buf, sizeof buf,
                  "<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"#cde\"/>\n",
                  X(face - m.blank_thickness()), Y(m.radius()), m.blank_thickness(), m.diameter);
    out += buf;
    // the diagonal at 45 degrees, its centre on the axis offset away from the focuser
    double dx = face + t.mirror_to_diagonal;
    double half = t.diagonal.major() / 2 * 0.70710678;
    std::snprintf(buf, sizeof buf,
                  "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#36c\" "
                  "stroke-width=\"2\"/>\n",
                  X(dx - half), Y(-half - t.diagonal.offset), X(dx + half),
                  Y(half - t.diagonal.offset));
    out += buf;
    // the cone: from the mirror's edges to the diagonal, then up to the focus
    double focus_y = t.throw_;
    std::snprintf(buf, sizeof buf,
                  "<path d=\"M %.1f %.1f L %.1f %.1f L %.1f %.1f M %.1f %.1f L %.1f %.1f L %.1f "
                  "%.1f\" stroke=\"#c63\" stroke-width=\"0.5\"/>\n",
                  X(face), Y(m.radius()), X(dx), Y(t.diagonal.minor / 2), X(dx), Y(focus_y),
                  X(face), Y(-m.radius()), X(dx), Y(-t.diagonal.minor / 2), X(dx), Y(focus_y));
    out += buf;
    // the focuser on the tube's top, the focus at its end
    std::snprintf(buf, sizeof buf,
                  "<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\"/>\n"
                  "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"2\" fill=\"#c63\" stroke=\"none\"/>\n",
                  X(dx - 18), Y(t.outside / 2 + parts.focuser), 36.0, parts.focuser, X(dx),
                  Y(focus_y));
    out += buf;
    std::snprintf(buf, sizeof buf,
                  "<text x=\"%.1f\" y=\"%.1f\" font-family=\"sans-serif\" font-size=\"10\" "
                  "fill=\"#222\" stroke=\"none\">%.0f mm long, %.0f mm wide</text>\n",
                  X(0), height - 5, t.length, t.outside);
    out += buf;
    out += "</svg>\n";
    return out;
}

}  // namespace cl
