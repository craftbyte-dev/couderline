#include "couderline/ronchi.hpp"

#include <cmath>
#include <cstdio>
#include <string>

#include "couderline/error.hpp"
#include "couderline/units.hpp"

namespace cl::ronchi {

double Grating::period() const {
    if (!(lpi > 0) || !std::isfinite(lpi)) {
        throw DesignError("a grating has some lines to the inch");
    }
    return units::inch / lpi;
}

double crossing(const Mirror& m, const Grating& g, double x, double y) {
    double rho2 = x * x + y * y;
    double R = m.curvature();
    // the zone's own focus, as a moving source sees it: -K rho^2 / 2R beyond the centre's
    double own = -m.conic * rho2 / (2 * R);
    return 2 * x * (g.offset - own) / R;
}

bool dark(const Mirror& m, const Grating& g, double x, double y) {
    double half = g.period() / 2;
    // lines and spaces alternate every half period; the axis falls in the middle of a space
    double k = std::floor(crossing(m, g, x, y) / half + 0.5);
    return static_cast<long long>(std::abs(k)) % 2 == 1;
}

double bands(const Mirror& m, const Grating& g) {
    m.check();
    double across = 2 * m.radius() * 2 * std::abs(g.offset) / m.curvature();
    return across / g.period();
}

namespace {

/// The disc and its dark bands, drawn with its corner at (x0, y0).
std::string draw(const Mirror& m, const Grating& g, int pixels, int x0, int y0) {
    double r = m.radius();
    double step = 2 * r / pixels;
    std::string out;
    char buf[200];
    std::snprintf(buf, sizeof buf,
                  "<circle cx=\"%g\" cy=\"%g\" r=\"%g\" fill=\"#f4f1e6\" stroke=\"#333\"/>\n",
                  x0 + pixels / 2.0, y0 + pixels / 2.0, pixels / 2.0);
    out += buf;
    out += "<g fill=\"#222\">\n";
    for (int row = 0; row < pixels; ++row) {
        double y = r - (row + 0.5) * step;
        int start = -1;
        for (int col = 0; col <= pixels; ++col) {
            double x = -r + (col + 0.5) * step;
            bool in = col < pixels && x * x + y * y <= r * r && dark(m, g, x, y);
            if (in && start < 0) {
                start = col;
            } else if (!in && start >= 0) {
                std::snprintf(buf, sizeof buf,
                              "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"1\"/>\n", x0 + start,
                              y0 + row, col - start);
                out += buf;
                start = -1;
            }
        }
    }
    out += "</g>\n";
    return out;
}

}  // namespace

std::string svg(const Mirror& m, const Grating& g, int pixels) {
    m.check();
    g.period();
    if (pixels < 20 || pixels > 2000) {
        throw DesignError("a ronchigram is drawn 20 to 2000 pixels across");
    }
    char buf[200];
    std::snprintf(buf, sizeof buf,
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %d %d\" width=\"%d\" "
                  "height=\"%d\">\n",
                  pixels, pixels, pixels, pixels);
    return std::string(buf) + draw(m, g, pixels, 0, 0) + "</svg>\n";
}

std::string strip_svg(const Mirror& m, double lpi, const std::vector<double>& offsets, int pixels) {
    m.check();
    if (offsets.empty() || offsets.size() > 8) {
        throw DesignError("a strip shows one to eight offsets");
    }
    if (pixels < 20 || pixels > 600) {
        throw DesignError("each ronchigram of a strip is drawn 20 to 600 pixels across");
    }
    int gap = 12;
    int label = 16;
    int n = static_cast<int>(offsets.size());
    int width = n * pixels + (n + 1) * gap;
    int height = pixels + 2 * gap + label;
    char buf[200];
    std::snprintf(buf, sizeof buf,
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %d %d\" width=\"%d\" "
                  "height=\"%d\" font-family=\"sans-serif\" font-size=\"11\">\n",
                  width, height, width, height);
    std::string out = buf;
    for (int i = 0; i < n; ++i) {
        Grating g{lpi, offsets[static_cast<std::size_t>(i)]};
        g.period();
        int x0 = gap + i * (pixels + gap);
        out += draw(m, g, pixels, x0, gap);
        std::snprintf(buf, sizeof buf,
                      "<text x=\"%g\" y=\"%d\" text-anchor=\"middle\">%+.1f mm</text>\n",
                      x0 + pixels / 2.0, gap + pixels + label, g.offset);
        out += buf;
    }
    return out + "</svg>\n";
}

}  // namespace cl::ronchi
