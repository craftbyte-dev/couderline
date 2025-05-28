#include "couderline/lap.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "couderline/error.hpp"

namespace cl {

namespace {

// the area of a square of side s centred at (cx, cy) inside a circle of radius r at the origin,
// integrated across in x with the y extent taken exactly
double inside_circle(double cx, double cy, double s, double r) {
    const int n = 200;
    double dx = s / n;
    double sum = 0;
    for (int i = 0; i < n; ++i) {
        double x = cx - s / 2 + (i + 0.5) * dx;
        if (std::abs(x) >= r) {
            continue;
        }
        double h = std::sqrt(r * r - x * x);
        double lo = std::max(cy - s / 2, -h);
        double hi = std::min(cy + s / 2, h);
        if (hi > lo) {
            sum += (hi - lo) * dx;
        }
    }
    return sum;
}

double round_to(double v, double step) {
    return std::round(v / step) * step;
}

}  // namespace

Lap lap(const Mirror& m, double facet, double channel, double thickness) {
    m.check();
    if (facet < 0 || channel < 0 || !(thickness > 0)) {
        throw DesignError("a lap's facets, channels and pitch cannot be less than nothing");
    }
    Lap l{};
    l.diameter = m.diameter;
    l.facet = facet > 0 ? facet : std::clamp(round_to(m.diameter / 7, 1), 12.0, 40.0);
    l.channel = channel > 0 ? channel : std::clamp(round_to(l.facet / 6, 0.5), 2.0, 6.0);
    if (l.channel >= l.facet) {
        throw DesignError("a lap's channels must be narrower than its facets");
    }
    if (l.facet > m.diameter / 3) {
        throw DesignError("facets that large leave too few on the lap to work a figure");
    }
    l.thickness = thickness;
    double pitch = l.facet + l.channel;
    l.offset = pitch / 4;
    double r = m.radius();
    int reach = static_cast<int>(std::ceil(r / pitch)) + 1;
    double square = l.facet * l.facet;
    for (int i = -reach; i <= reach; ++i) {
        for (int j = -reach; j <= reach; ++j) {
            // a facet's centre: the grid's channels are set off a quarter from the centre
            double x = i * pitch + l.offset;
            double y = j * pitch + l.offset;
            double share = inside_circle(x, y, l.facet, r) / square;
            if (share < smallest_part) {
                continue;
            }
            l.facets.push_back({x, y, share});
            if (share > 0.999) {
                ++l.whole;
            } else {
                ++l.part;
            }
            l.area += share * square;
        }
    }
    l.grams = l.area * thickness / 1000 * pitch_density;
    return l;
}

int pitch_grade(double room) {
    if (!(room > -10 && room < 45)) {
        throw DesignError("a room's temperature from -10 C to 45 C");
    }
    if (room < 18) {
        return 55;
    }
    return room < 24 ? 64 : 73;
}

std::string lap_svg(const Lap& l) {
    double margin = 10;
    double size = l.diameter + 2 * margin;
    double c = size / 2;
    std::string out;
    char buf[400];
    std::snprintf(buf, sizeof buf,
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.1fmm\" height=\"%.1fmm\" "
                  "viewBox=\"0 0 %.1f %.1f\" fill=\"none\" stroke=\"#222\" stroke-width=\"0.5\">\n",
                  size, size, size, size);
    out += buf;
    std::snprintf(buf, sizeof buf,
                  "<defs><clipPath id=\"edge\"><circle cx=\"%.2f\" cy=\"%.2f\" "
                  "r=\"%.2f\"/></clipPath></defs>\n",
                  c, c, l.diameter / 2);
    out += buf;
    out += "<g clip-path=\"url(#edge)\" fill=\"#ccc\">\n";
    for (const Facet& f : l.facets) {
        std::snprintf(buf, sizeof buf,
                      "<rect x=\"%.2f\" y=\"%.2f\" width=\"%.2f\" height=\"%.2f\"/>\n",
                      c + f.x - l.facet / 2, c - f.y - l.facet / 2, l.facet, l.facet);
        out += buf;
    }
    out += "</g>\n";
    std::snprintf(buf, sizeof buf, "<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\"/>\n", c, c,
                  l.diameter / 2);
    out += buf;
    // a cross at the centre, to show the grid is set off from it
    std::snprintf(buf, sizeof buf, "<path d=\"M%.2f %.2fh6M%.2f %.2fv6\" stroke=\"#c00\"/>\n",
                  c - 3, c, c, c - 3);
    out += buf;
    out += "</svg>\n";
    return out;
}

}  // namespace cl
