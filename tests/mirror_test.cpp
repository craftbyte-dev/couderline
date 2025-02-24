#include "couderline/mirror.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

cl::Mirror six() {
    return cl::Mirror{152.4, 1219.2};
}

}  // namespace

TEST_CASE("a six inch f/8") {
    cl::Mirror m = six();
    m.check();
    CHECK_THAT(m.focal_ratio(), WithinAbs(8, 1e-12));
    CHECK_THAT(m.curvature(), WithinAbs(2438.4, 1e-9));
    // r^2 / 2R for a mirror this slow: 76.2^2 / 4876.8, 1.19 mm
    CHECK_THAT(m.sagitta(), WithinAbs(1.1909, 1e-4));
    CHECK_THAT(m.sagitta(), WithinRel(m.radius() * m.radius() / (2 * m.curvature()), 1e-3));
}

TEST_CASE("the sag of a conic") {
    cl::Mirror m = six();
    // a paraboloid is r^2 / 2R exactly
    CHECK_THAT(m.sag(50), WithinRel(50.0 * 50 / (2 * m.curvature()), 1e-12));
    cl::Mirror sphere = m;
    sphere.conic = 0;
    CHECK_THAT(sphere.sag(m.radius()), WithinRel(m.sagitta(), 1e-12));
    CHECK_THAT(m.sag(0), WithinAbs(0, 1e-15));
    cl::Mirror steep{100, 100};
    steep.conic = 30;
    CHECK_THROWS_AS(steep.sag(50), cl::DesignError);
}

TEST_CASE("what figuring takes off") {
    cl::Mirror m = six();
    // r^4 / 8R^3 at the edge: 76.2^4 / (8 * 2438.4^3), about 0.29 um
    double edge = m.departure(m.radius());
    CHECK_THAT(edge, WithinRel(std::pow(76.2, 4) / (8 * std::pow(2438.4, 3)), 1e-3));
    CHECK(edge > 0);
    CHECK_THAT(m.best_sphere_departure(), WithinRel(edge / 4, 1e-12));
    // a faster mirror has far more to take off: the departure goes as the cube of the speed
    cl::Mirror fast{152.4, 609.6};
    CHECK(fast.departure(fast.radius()) > 7.9 * edge);
}

TEST_CASE("the blank") {
    cl::Mirror m = six();
    CHECK_THAT(m.blank_thickness(), WithinAbs(25.4, 1e-12));
    CHECK_THAT(m.aspect(), WithinAbs(6, 1e-12));
    // a 152.4 by 25.4 mm disc of pyrex is 1.033 kg; the 1.19 mm curve takes 24 g of it
    CHECK_THAT(m.weight(), WithinAbs(1.0090, 1e-3));
    m.glass = "quartz";
    CHECK(m.weight() < 1.02);
    m.thickness = 19;
    CHECK_THAT(m.aspect(), WithinAbs(152.4 / 19, 1e-12));
}

TEST_CASE("glasses by name") {
    CHECK_THAT(cl::glass("Pyrex").expansion, WithinAbs(3.25, 1e-12));
    CHECK(cl::glass("zerodur").expansion < cl::glass("quartz").expansion);
    try {
        cl::glass("crown");
        FAIL("no throw");
    } catch (const cl::InputError& e) {
        CHECK(std::string(e.what()).starts_with("no glass \"crown\"; there are plate, pyrex"));
    }
}

TEST_CASE("mirrors that cannot be") {
    CHECK_THROWS_AS((cl::Mirror{0, 1000}.check()), cl::DesignError);
    CHECK_THROWS_AS((cl::Mirror{200, 150}.check()), cl::DesignError);
    cl::Mirror m = six();
    m.thickness = -1;
    CHECK_THROWS_AS(m.check(), cl::DesignError);
    m.thickness = 20;
    m.glass = "crown";
    CHECK_THROWS_AS(m.check(), cl::InputError);
}
