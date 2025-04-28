#include "couderline/check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "couderline/cell.hpp"
#include "couderline/diagonal.hpp"
#include "couderline/thermal.hpp"
#include "couderline/tolerance.hpp"
#include "couderline/tube.hpp"

namespace cl {
namespace {

std::string f(const char* format, double a, double b = 0) {
    char buf[240];
    std::snprintf(buf, sizeof buf, format, a, b);
    return buf;
}

}  // namespace

int zones_wanted(const Mirror& m) {
    int n = std::max(4, static_cast<int>(std::ceil(m.diameter / 30)));
    return m.focal_ratio() < 5 ? n + 2 : n;
}

std::vector<Finding> check(const Project& p) {
    using L = Finding::Level;
    const Mirror& m = p.mirror;
    m.check();
    std::vector<Finding> out;
    double F = m.focal_ratio();
    if (F < 3.5) {
        out.push_back({L::warning, f("at f/%.1f the figure is hard to make and to test; a first "
                                     "mirror is easier at f/5 or slower",
                                     F)});
    } else if (F < 4.5) {
        out.push_back(
            {L::note, f("at f/%.1f a coma corrector helps for wide fields and cameras", F)});
    }
    if (sphere_will_do(m, p.wavelength)) {
        out.push_back({L::note, "a sphere is within a quarter wave: no parabolising is needed"});
    } else if (conic_tolerance(m, rayleigh, p.wavelength) < 0.15) {
        out.push_back(
            {L::note, f("the conic must be held within %.2f: test with care, and with many zones",
                        conic_tolerance(m, rayleigh, p.wavelength))});
    }
    if (m.aspect() > 10) {
        out.push_back(
            {L::warning, f("a blank %.0f times as wide as it is thick flexes on most cells; "
                           "a thicker blank, or a careful 18 point cell",
                           m.aspect())});
    }
    int want = zones_wanted(m);
    if (static_cast<int>(p.zones.size()) < want) {
        out.push_back(
            {L::note, f("%.0f zones leave the figure coarsely read; %.0f suit this mirror",
                        static_cast<double>(p.zones.size()), want)});
    }
    if (!p.zones.empty()) {
        double edge = p.zones.back().outer - p.zones.back().inner;
        if (edge < 4) {
            out.push_back({L::warning, f("the edge zone is %.1f mm wide, too narrow to read; fewer "
                                         "zones, or edges chosen by hand",
                                         edge)});
        }
    }
    // a Cassegrain's secondary is laid out by its own command; only a Newtonian has a diagonal
    if (p.telescope == Project::Telescope::newtonian) {
        Tube t = layout(m, p.tube);
        if (p.diagonal) {
            Diagonal least = size_diagonal(m, t.throw_, 0);
            if (*p.diagonal < least.minor) {
                out.push_back(
                    {L::warning, f("a %.0f mm diagonal is smaller than the %.1f mm cone it must "
                                   "catch at the focus",
                                   *p.diagonal, least.minor)});
            } else if (lit_field(m, t.throw_, *p.diagonal) < 5) {
                out.push_back(
                    {L::note, f("a %.0f mm diagonal lights only %.1f mm of the field fully",
                                *p.diagonal, lit_field(m, t.throw_, *p.diagonal))});
            }
        }
        double obstructed = (p.diagonal ? *p.diagonal : t.diagonal.minor) / m.diameter;
        if (obstructed > 0.3) {
            out.push_back({L::warning, f("the diagonal blocks %.0f%% of the aperture, which costs "
                                         "contrast; a lower focuser or a smaller lit field",
                                         obstructed * 100)});
        }
    }
    Cooling c = cooling(m, 10);
    if (c.minutes > 60) {
        out.push_back(
            {L::note, f("ten degrees warm it takes %.0f minutes to settle in still air; a "
                        "fan behind the cell shortens it",
                        c.minutes)});
    }
    std::stable_sort(out.begin(), out.end(), [](const Finding& a, const Finding& b) {
        return a.level == L::warning && b.level == L::note;
    });
    return out;
}

}  // namespace cl
