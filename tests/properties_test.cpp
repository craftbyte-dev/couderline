// What holds for every mirror, not just the ones the other tests pick. Each case draws mirrors at
// random from a fixed seed, so a failure is the same every run and can be looked into.

#include <algorithm>
#include <cmath>
#include <random>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/astigmatism.hpp"
#include "couderline/cassegrain.hpp"
#include "couderline/dew.hpp"
#include "couderline/diagonal.hpp"
#include "couderline/error.hpp"
#include "couderline/grinding.hpp"
#include "couderline/lap.hpp"
#include "couderline/measure.hpp"
#include "couderline/mtf.hpp"
#include "couderline/reduction.hpp"
#include "couderline/rocker.hpp"
#include "couderline/sag.hpp"
#include "couderline/spherometer.hpp"
#include "couderline/spider.hpp"
#include "couderline/startest.hpp"
#include "couderline/text.hpp"
#include "couderline/tolerance.hpp"
#include "couderline/units.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace fc = cl::foucault;

namespace {

/// Mirrors from 75 mm to 600 mm across, f/3.5 to f/12, figured to conics from -1.6 to 0.
struct Draw {
    std::mt19937 rng{2602};
    double uniform(double a, double b) { return std::uniform_real_distribution<double>(a, b)(rng); }
    int whole(int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); }
    cl::Mirror mirror() {
        double d = uniform(75, 600);
        cl::Mirror m{d, d * uniform(3.5, 12)};
        m.conic = uniform(-1.6, 0);
        return m;
    }
};

}  // namespace

TEST_CASE("readings of any conic reduce to that conic and no error") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        cl::Mirror m = draw.mirror();
        auto zones = fc::screen(m, draw.whole(3, 14), draw.uniform(0, m.radius() * 0.3),
                                draw.whole(0, 1) ? fc::ReadAt::area : fc::ReadAt::middle);
        auto source = draw.whole(0, 1) ? fc::Source::fixed : fc::Source::moving;
        double offset = draw.uniform(-2, 2);
        auto readings = fc::readings(m, zones, source);
        for (double& r : readings) {
            // a tester zeroed anywhere reads the same differences
            r += offset;
        }
        auto r = fc::reduce(m, zones, readings, source);
        INFO("D " << m.diameter << " F " << m.focal << " K " << m.conic << " zones "
                  << zones.size());
        CHECK_THAT(r.conic, WithinAbs(m.conic, 1e-6));
        CHECK_THAT(r.conic_error, WithinAbs(0, 1e-6));
        CHECK_THAT(r.pv, WithinAbs(0, 1e-6));
        CHECK(cl::judge(m, r, source).advice.starts_with("within every tolerance"));
    }
}

TEST_CASE("a conic away from the one wanted shows its error, and the sign of it") {
    Draw draw;
    for (int i = 0; i < 200; ++i) {
        cl::Mirror want = draw.mirror();
        cl::Mirror made = want;
        made.conic = want.conic + draw.uniform(-0.5, 0.5);
        auto zones = fc::screen(want, 8);
        auto r = fc::reduce(want, zones, fc::readings(made, zones));
        CHECK_THAT(r.conic, WithinAbs(made.conic, 1e-6));
        // the error goes with how far the conic is off, as the sphere's does
        auto sphere =
            fc::reduce(want, zones, fc::readings(cl::Mirror{want.diameter, want.focal, 0}, zones));
        double scale = std::abs(made.conic - want.conic) / std::abs(want.conic);
        if (std::abs(want.conic) > 0.2) {
            CHECK_THAT(r.pv, WithinRel(sphere.pv * scale, 1e-6));
        }
    }
}

TEST_CASE("every screen is of equal areas from its hole to the edge") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        cl::Mirror m = draw.mirror();
        int n = draw.whole(2, 20);
        double hole = draw.uniform(0, m.radius() * 0.8);
        auto z = fc::screen(m, n, hole);
        REQUIRE(z.size() == static_cast<std::size_t>(n));
        double area = (m.radius() * m.radius() - hole * hole) / n;
        for (std::size_t k = 0; k < z.size(); ++k) {
            CHECK_THAT(z[k].outer * z[k].outer - z[k].inner * z[k].inner, WithinRel(area, 1e-9));
            CHECK(z[k].centre() > z[k].inner);
            CHECK(z[k].centre() < z[k].outer);
            if (k > 0) {
                CHECK(z[k].inner == z[k - 1].outer);
            }
        }
    }
}

TEST_CASE("a spherometer's reading and the radius it gives undo each other") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        double span = draw.uniform(20, 150);
        cl::Spherometer s{span, draw.uniform(0, 5)};
        double radius = draw.uniform(span * 1.5, 40000);
        CHECK_THAT(s.concave(s.reading(radius)), WithinRel(radius, 1e-9));
    }
}

TEST_CASE("a diagonal lights the field it was sized for") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        cl::Mirror m = draw.mirror();
        double throw_ = draw.uniform(m.focal * 0.05, m.focal * 0.2);
        double field = draw.uniform(0, m.diameter * 0.1);
        try {
            cl::Diagonal d = cl::size_diagonal(m, throw_, field);
            CHECK_THAT(d.field, WithinAbs(field, 1e-6));
            CHECK(cl::stock_diagonal(m, throw_, field).field >= field - 1e-9);
        } catch (const cl::DesignError&) {
            // a diagonal half the mirror is refused; that is a design, not a failure
        }
    }
}

TEST_CASE("every Cassegrain is free of spherical aberration on the axis") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        double D = draw.uniform(100, 600);
        double f1 = D * draw.uniform(2, 5);
        double F = f1 * draw.uniform(2, 6);
        double back = draw.uniform(0, f1 * 0.4);
        auto kind = static_cast<cl::Cassegrain>(draw.whole(0, 2));
        cl::TwoMirror t = cl::cassegrain(D, f1, F, back, kind);
        double m = t.magnification;
        double lhs = (t.primary_conic + 1) * std::pow(m, 3);
        double rhs = t.height_ratio * std::pow(m - 1, 3) *
                     (t.secondary_conic + std::pow((m + 1) / (m - 1), 2));
        CHECK_THAT(lhs, WithinAbs(rhs, 1e-6 * std::max(1.0, std::abs(lhs))));
        CHECK_THAT(t.to_focus / t.inside, WithinRel(m, 1e-9));
    }
}

TEST_CASE("units read back, and numbers print and read back") {
    Draw draw;
    using cl::units::Kind;
    for (int i = 0; i < 300; ++i) {
        double v = draw.uniform(-500, 500);
        for (const char* unit : {"mm", "cm", "m", "in", "ft"}) {
            double base = cl::units::parse(cl::text::fixed(v, 6) + " " + unit, Kind::length);
            CHECK_THAT(cl::units::express(base, unit, Kind::length), WithinAbs(v, 1e-6));
        }
        CHECK_THAT(*cl::text::number(cl::text::fixed(v, 9)), WithinAbs(v, 1e-9));
    }
}

TEST_CASE("every figure departs from the spheres the way its conic says") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        cl::Mirror m = draw.mirror();
        auto rows = cl::sag_table(m, draw.whole(4, 40));
        double edge = rows.back().departure;
        double deepest = 0;
        for (std::size_t k = 0; k < rows.size(); ++k) {
            const auto& p = rows[k];
            // a prolate figure is flatter than its centre's sphere everywhere, the more so
            // further out
            CHECK(p.departure >= -1e-15);
            if (k > 0) {
                CHECK(p.departure >= rows[k - 1].departure - 1e-15);
            }
            deepest = std::max(deepest, std::abs(p.from_best));
        }
        CHECK_THAT(rows.front().from_best, WithinAbs(0, 1e-15));
        CHECK_THAT(rows.back().from_best, WithinAbs(0, 1e-12));
        CHECK(cl::best_sphere_curvature(m) >= m.curvature() - 1e-9);
        // a quarter of the edge departure, as near as the table's steps come to the 0.707 zone
        CHECK(deepest <= edge / 4 * 1.01 + 1e-15);
    }
}

TEST_CASE("a source and its image may be swapped, and a deeper curve has less to go") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        double u = draw.uniform(500, 60000);
        double v = draw.uniform(500, 6000);
        auto a = cl::from_conjugates(u, v, 1);
        auto b = cl::from_conjugates(v, u, 1);
        CHECK_THAT(a.curvature, WithinRel(b.curvature, 1e-12));
        CHECK_THAT(a.uncertainty, WithinRel(b.uncertainty, 1e-12));
        // the focal length is shorter than either distance
        CHECK(a.focal() < std::min(u, v));
        cl::Mirror m = draw.mirror();
        double R = m.curvature();
        CHECK_THAT(cl::sagitta_to_go(m, R), WithinAbs(0, 1e-12));
        CHECK(cl::sagitta_to_go(m, R * 1.05) > 0);
        CHECK(cl::sagitta_to_go(m, R * 0.95) < 0);
    }
}

TEST_CASE("an MTF lies between nothing and one, and falls without an obstruction") {
    Draw draw;
    for (int i = 0; i < 200; ++i) {
        double e = draw.uniform(0, 0.5);
        double last = 1;
        for (int k = 1; k <= 50; ++k) {
            double v = k / 50.0;
            double clear = cl::mtf(v, 0);
            double o = cl::mtf(v, e);
            CHECK(clear <= last + 1e-12);
            last = clear;
            CHECK(o >= 0);
            CHECK(o <= 1);
            if (v >= (1 + e) / 2) {
                CHECK_THAT(o, WithinRel(clear / (1 - e * e), 1e-9));
            }
            double w = draw.uniform(0, 0.18);
            CHECK(cl::aberration_factor(v, w) <= 1);
            CHECK(cl::aberration_factor(v, w) >= 0);
        }
    }
}

TEST_CASE("a dew point rises with the humidity and reads back as it") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        double air = draw.uniform(-30, 35);
        double rh = draw.uniform(5, 99);
        double d = cl::dew_point(air, rh);
        CHECK(cl::dew_point(air, rh + 1) > d);
        CHECK_THAT(cl::humidity(air, d), WithinRel(rh, 1e-9));
        if (air >= 0) {
            CHECK(d < air);
        }
    }
}

TEST_CASE("every lap has its centre on pitch and no facets overlapping") {
    Draw draw;
    for (int i = 0; i < 100; ++i) {
        cl::Mirror m = draw.mirror();
        auto l = cl::lap(m);
        double disc = 3.14159265358979 * m.radius() * m.radius();
        CHECK(l.area < disc);
        CHECK(l.area > 0.4 * disc);
        bool centre = false;
        for (std::size_t a = 0; a < l.facets.size(); ++a) {
            const auto& f = l.facets[a];
            CHECK(f.inside >= cl::smallest_part);
            if (std::abs(f.x) < l.facet / 2 && std::abs(f.y) < l.facet / 2) {
                centre = true;
            }
            for (std::size_t b = a + 1; b < l.facets.size(); ++b) {
                const auto& g = l.facets[b];
                double apart = std::max(std::abs(f.x - g.x), std::abs(f.y - g.y));
                CHECK(apart >= l.facet + l.channel - 1e-9);
            }
        }
        CHECK(centre);
    }
}

TEST_CASE("astigmatism at its tolerance is a quarter wave, and splits back into its parts") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        cl::Mirror m = draw.mirror();
        double tol = cl::astigmatism_tolerance(m);
        CHECK_THAT(cl::astigmatism_pv(m, tol), WithinRel(0.25 * 0.00055, 1e-9));
        double own = draw.uniform(-0.5, 0.5);
        double stand = draw.uniform(-0.5, 0.5);
        auto a = cl::astigmatism(m, own + stand, fc::Source::moving, stand - own);
        CHECK_THAT(*a.mirror, WithinAbs(own, 1e-12));
        CHECK_THAT(*a.stand, WithinAbs(stand, 1e-12));
    }
}

TEST_CASE("a star test's rack is the defocus asked for") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        cl::Mirror m = draw.mirror();
        double waves = draw.uniform(1, 40);
        auto t = cl::star_test(m, waves);
        double F = m.focal_ratio();
        CHECK_THAT(t.rack / (8 * F * F) / 0.00055, WithinRel(waves, 1e-9));
        CHECK_THAT(t.disc * F, WithinRel(t.rack, 1e-12));
    }
}

TEST_CASE("matched pads make the pushes alike at 45 degrees for any Dobsonian") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        double tube = draw.uniform(2, 60);
        double box = draw.uniform(0, 40);
        double bearing = draw.uniform(50, 400);
        double lever = draw.uniform(300, 2500);
        double mu = draw.uniform(0.04, 0.3);
        auto r = cl::rocker(tube, box, bearing, lever, 1, mu, mu);
        auto m = cl::rocker(tube, box, bearing, lever, r.matched_pads, mu, mu);
        CHECK_THAT(m.motions[2].round, WithinRel(m.motions[2].up, 1e-9));
    }
}

TEST_CASE("a spider blocks in proportion to its vanes") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        cl::Mirror m = draw.mirror();
        double w = draw.uniform(0.2, m.diameter / 20);
        double o = draw.uniform(0, 0.4);
        auto one = cl::spider_cost(m, {1, w}, o);
        int n = draw.whole(2, 8);
        auto many = cl::spider_cost(m, {n, w}, o);
        CHECK_THAT(many.blocked, WithinRel(n * one.blocked, 1e-12));
        CHECK(many.blocked < 1);
        CHECK(many.spikes % 2 == 0);
    }
}

TEST_CASE("hogging takes out the curve's glass, and less when part is cut") {
    Draw draw;
    for (int i = 0; i < 300; ++i) {
        cl::Mirror m = draw.mirror();
        auto stages = cl::schedule(m);
        double whole = cl::glass_for(m, stages.front(), true);
        double a = m.radius();
        double h = m.sagitta();
        double density = cl::glass(m.glass).density;
        CHECK_THAT(whole, WithinRel(3.14159265358979 * h * (3 * a * a + h * h) / 6 * density / 1000,
                                    1e-9));
        double cut = draw.uniform(0, h);
        CHECK(cl::glass_for(m, stages.front(), true, cut) <= whole + 1e-12);
        for (const auto& s : stages) {
            double g = cl::grit_for(s, m.diameter);
            CHECK(g >= s.wets * cl::grit_per_wet(m.diameter));
            CHECK(std::fmod(g, 5.0) == 0);
        }
    }
}
