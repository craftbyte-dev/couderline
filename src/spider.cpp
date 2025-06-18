#include "couderline/spider.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {

namespace {
constexpr double pi = 3.14159265358979323846;
}

SpiderCost spider_cost(const Mirror& m, const Spider& s, double obstruction) {
    m.check();
    if (s.vanes < 1 || s.vanes > 8) {
        throw DesignError("a spider has one to eight vanes");
    }
    if (!(s.width > 0) || s.width > m.diameter / 10) {
        throw DesignError("a vane is thinner than a tenth of the mirror");
    }
    if (!(obstruction >= 0 && obstruction < 1)) {
        throw DesignError("an obstruction is a fraction of the aperture, below 1");
    }
    // each vane crosses the light from the diagonal's shadow out to the mirror's edge
    double reach = m.radius() * (1 - obstruction);
    double clear = pi * m.radius() * m.radius() * (1 - obstruction * obstruction);
    SpiderCost c{};
    c.blocked = s.vanes * s.width * reach / clear;
    if (s.curved) {
        c.spikes = 0;
    } else {
        c.spikes = s.vanes % 2 == 0 ? s.vanes : 2 * s.vanes;
    }
    c.in_spikes = c.blocked;
    c.spread = m.diameter / s.width;
    return c;
}

}  // namespace cl
