#include "couderline/foucault.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl::foucault {

double Zone::centre() const {
    if (at == ReadAt::area) {
        return std::sqrt((inner * inner + outer * outer) / 2);
    }
    return (inner + outer) / 2;
}

std::vector<Zone> screen(const Mirror& m, int count, double hole, ReadAt at) {
    m.check();
    if (count < 2 || count > 20) {
        throw DesignError("a Couder screen has two to twenty zones");
    }
    double edge = m.radius();
    if (!(hole >= 0) || !(hole < edge * 0.9)) {
        throw DesignError("a screen's centre hole leaves room for the zones");
    }
    std::vector<Zone> out;
    double a0 = hole * hole;
    double step = (edge * edge - a0) / count;
    double inner = hole;
    for (int k = 1; k <= count; ++k) {
        double outer = k == count ? edge : std::sqrt(a0 + step * k);
        out.push_back({inner, outer, at});
        inner = outer;
    }
    return out;
}

double reading(const Mirror& m, double h, Source source) {
    if (!(h >= 0) || h > m.radius() * 1.0000001) {
        throw DesignError("a zone is on the mirror");
    }
    // the normal at height h on a conic crosses the axis -K h^2 / 2R beyond the centre's centre
    // of curvature, to the order that matters on any mirror slower than f/3
    double moving = -m.conic * h * h / (2 * m.curvature());
    return source == Source::moving ? moving : 2 * moving;
}

std::vector<double> readings(const Mirror& m, const std::vector<Zone>& zones, Source source) {
    std::vector<double> out;
    if (zones.empty()) {
        return out;
    }
    double zero = reading(m, zones.front().centre(), source);
    for (const Zone& z : zones) {
        out.push_back(reading(m, z.centre(), source) - zero);
    }
    return out;
}

}  // namespace cl::foucault
