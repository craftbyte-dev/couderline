#include "couderline/thermal.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE("a six inch settling in still air") {
    cl::Mirror m{152.4, 1219.2};
    cl::Cooling c = cl::cooling(m, 10);
    // a 25 mm disc of pyrex: about three quarters of an hour a time constant
    CHECK(c.time_constant > 30);
    CHECK(c.time_constant < 60);
    CHECK_THAT(c.minutes, WithinRel(c.time_constant * std::log(20.0), 1e-12));
}

TEST_CASE("a fan and a thinner mirror") {
    cl::Mirror m{152.4, 1219.2};
    CHECK_THAT(cl::cooling(m, 10, 0.5, cl::fan).time_constant,
               WithinRel(cl::cooling(m, 10).time_constant * cl::still_air / cl::fan, 1e-12));
    cl::Mirror thin{152.4, 1219.2, -1, 12.7};
    CHECK(cl::cooling(thin, 10).time_constant < cl::cooling(m, 10).time_constant * 0.6);
}

TEST_CASE("already near the air") {
    cl::Mirror m{152.4, 1219.2};
    CHECK_THAT(cl::cooling(m, 0.4).minutes, WithinAbs(0, 1e-12));
}

TEST_CASE("the focus moves as it cools") {
    cl::Mirror m{152.4, 1219.2};
    // pyrex shrinks 3.25 ppm a kelvin: 10 K takes 0.04 mm off a 1219 mm focus
    CHECK_THAT(cl::cooling(m, 10).focus_shift, WithinAbs(3.25e-6 * 1219.2 * 10, 1e-12));
    m.glass = "plate";
    m.thickness = 25.4;
    CHECK(cl::cooling(m, 10).focus_shift > 0.1);
}

TEST_CASE("cooling that cannot be") {
    cl::Mirror m{152.4, 1219.2};
    CHECK_THROWS_AS(cl::cooling(m, 0), cl::DesignError);
    CHECK_THROWS_AS(cl::cooling(m, 10, 0), cl::DesignError);
    CHECK_THROWS_AS(cl::cooling(m, 10, 0.5, 0), cl::DesignError);
}
