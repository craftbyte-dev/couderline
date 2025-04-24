#include "couderline/foucault.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace fc = cl::foucault;

namespace {

cl::Mirror six() {
    return cl::Mirror{152.4, 1219.2};
}

}  // namespace

TEST_CASE("a Couder screen in equal areas") {
    auto z = fc::screen(six(), 4);
    REQUIRE(z.size() == 4);
    CHECK_THAT(z.front().inner, WithinAbs(0, 1e-12));
    CHECK_THAT(z.back().outer, WithinAbs(76.2, 1e-12));
    // the first zone of four holds a quarter of the area: half the radius
    CHECK_THAT(z[0].outer, WithinAbs(38.1, 1e-9));
    for (const auto& zone : z) {
        double area = zone.outer * zone.outer - zone.inner * zone.inner;
        CHECK_THAT(area, WithinRel(76.2 * 76.2 / 4, 1e-9));
    }
    // equal areas make the zones narrower towards the edge
    CHECK(z[3].outer - z[3].inner < z[0].outer - z[0].inner);
}

TEST_CASE("a screen with a centre hole") {
    auto z = fc::screen(six(), 5, 15);
    CHECK_THAT(z.front().inner, WithinAbs(15, 1e-12));
    double area = (76.2 * 76.2 - 15 * 15) / 5;
    CHECK_THAT(z[2].outer * z[2].outer - z[2].inner * z[2].inner, WithinRel(area, 1e-9));
}

TEST_CASE("the readings of a paraboloid") {
    cl::Mirror m = six();
    // h^2 / 2R at the edge of a six inch f/8 with the source moving: 76.2^2 / 4876.8 = 1.19 mm,
    // twice that with it fixed
    CHECK_THAT(fc::reading(m, 76.2), WithinAbs(1.190625, 1e-9));
    CHECK_THAT(fc::reading(m, 76.2, fc::Source::fixed), WithinAbs(2.38125, 1e-9));
    // with the source moving, a zone nulls where its normals cross the axis
    double h = 50;
    double slope = h / m.curvature();
    CHECK_THAT(fc::reading(m, h), WithinRel(m.sag(h) + h / slope - m.curvature(), 1e-12));
    cl::Mirror sphere = m;
    sphere.conic = 0;
    CHECK_THAT(fc::reading(sphere, 76.2), WithinAbs(0, 1e-15));
    // an ellipsoid half way to a paraboloid reads half
    cl::Mirror half = m;
    half.conic = -0.5;
    CHECK_THAT(fc::reading(half, 50), WithinRel(fc::reading(m, 50) / 2, 1e-12));
}

TEST_CASE("readings from the first zone") {
    cl::Mirror m = six();
    auto z = fc::screen(m, 4);
    auto r = fc::readings(m, z);
    REQUIRE(r.size() == 4);
    CHECK_THAT(r[0], WithinAbs(0, 1e-15));
    for (std::size_t i = 1; i < r.size(); ++i) {
        CHECK(r[i] > r[i - 1]);
    }
    double c3 = z[3].centre();
    double c0 = z[0].centre();
    CHECK_THAT(r[3], WithinRel((c3 * c3 - c0 * c0) / (2 * m.curvature()), 1e-12));
    CHECK(fc::readings(m, {}).empty());
}

TEST_CASE("screens and zones that cannot be") {
    CHECK_THROWS_AS(fc::screen(six(), 1), cl::DesignError);
    CHECK_THROWS_AS(fc::screen(six(), 21), cl::DesignError);
    CHECK_THROWS_AS(fc::screen(six(), 4, 75), cl::DesignError);
    CHECK_THROWS_AS(fc::reading(six(), 80), cl::DesignError);
    CHECK_THROWS_AS(fc::reading(six(), -1), cl::DesignError);
}

TEST_CASE("a zone read where it halves its area") {
    auto mid = fc::screen(six(), 4);
    auto area = fc::screen(six(), 4, 0, fc::ReadAt::area);
    for (std::size_t i = 0; i < mid.size(); ++i) {
        const auto& z = area[i];
        CHECK_THAT(z.centre(),
                   WithinRel(std::sqrt((z.inner * z.inner + z.outer * z.outer) / 2), 1e-12));
        // it stands a little out from the middle
        CHECK(z.centre() > mid[i].centre());
    }
    // the first zone moves out most, so from it the readings span less: 19.1 mm becomes 26.9 mm
    // at the centre, and the edge zone barely moves
    CHECK_THAT(area.front().centre(), WithinAbs(38.1 / std::sqrt(2.0), 1e-9));
    auto r = cl::foucault::readings(six(), area);
    CHECK(r.back() < cl::foucault::readings(six(), mid).back());
}
