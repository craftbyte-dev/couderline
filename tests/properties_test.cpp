// What holds for every mirror, not just the ones the other tests pick. Each case draws mirrors at
// random from a fixed seed, so a failure is the same every run and can be looked into.

#include <cmath>
#include <random>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/cassegrain.hpp"
#include "couderline/diagonal.hpp"
#include "couderline/error.hpp"
#include "couderline/reduction.hpp"
#include "couderline/spherometer.hpp"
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
