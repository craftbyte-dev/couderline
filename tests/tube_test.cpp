#include "couderline/tube.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;

TEST_CASE("room round a mirror") {
    CHECK(cl::clearance(152.4) == 25);
    CHECK(cl::clearance(400) == 40);
}

TEST_CASE("a tube for a six inch f/8") {
    cl::Mirror m{152.4, 1219.2};
    cl::Tube t = cl::layout(m);
    CHECK_THAT(t.inside, WithinAbs(202.4, 1e-9));
    CHECK_THAT(t.outside, WithinAbs(208.4, 1e-9));
    // half the outside, the focuser, and the travel kept inside focus
    CHECK_THAT(t.throw_, WithinAbs(104.2 + 60 + 15, 1e-9));
    CHECK_THAT(t.mirror_to_diagonal, WithinAbs(1219.2 - 179.2, 1e-9));
    CHECK_THAT(t.length, WithinAbs(50 + 1040 + 202.4, 1e-9));
    // the diagonal is sized for that throw and a 12 mm field
    // 12 + 140.4 * 179.2 / 1219.2 is 32.6 mm wanted, so the 38 mm stock diagonal
    CHECK(t.diagonal.minor == 38);
    CHECK(t.diagonal.field >= 12);
}

TEST_CASE("a low focuser and no field to light") {
    cl::Mirror m{152.4, 1219.2};
    cl::TubeParts p;
    p.focuser = 30;
    p.field = 0;
    cl::Tube t = cl::layout(m, p);
    CHECK(t.throw_ < cl::layout(m).throw_);
    CHECK(t.diagonal.minor <= 25);
}

TEST_CASE("tubes that cannot be") {
    cl::TubeParts tall;
    tall.focuser = 600;
    CHECK_THROWS_AS(cl::layout(cl::Mirror{152.4, 1219.2}, tall), cl::DesignError);
    cl::TubeParts odd;
    odd.wall = -1;
    CHECK_THROWS_AS(cl::layout(cl::Mirror{152.4, 1219.2}, odd), cl::DesignError);
    CHECK_THROWS_AS(cl::layout(cl::Mirror{200, 300}), cl::DesignError);
}
