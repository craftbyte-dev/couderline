#include "couderline/rocker.hpp"

#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "couderline/error.hpp"

using Catch::Approx;

TEST_CASE("the torques of the two motions") {
    auto r = cl::rocker(7, 5, 120, 900, 150, 0.1, 0.1);
    double g = 9.80665;
    CHECK(r.altitude_torque == Approx(0.1 * 7 * g / std::cos(cl::pad_angle) * 0.12));
    CHECK(r.azimuth_torque == Approx(0.1 * 12 * g * 0.15));
}

TEST_CASE("the matched pads make the two pushes alike at 45 degrees") {
    auto r = cl::rocker(7, 5, 120, 900, 150);
    auto m = cl::rocker(7, 5, 120, 900, r.matched_pads);
    const auto& at45 = m.motions[2];
    REQUIRE(at45.altitude == 45);
    CHECK(at45.round == Approx(at45.up));
}

TEST_CASE("the push round grows as the tube rises and the up push does not") {
    auto r = cl::rocker(7, 5, 120, 900, 150);
    REQUIRE(r.motions.size() == 6);
    for (std::size_t i = 1; i < r.motions.size(); ++i) {
        CHECK(r.motions[i].round > r.motions[i - 1].round);
        CHECK(r.motions[i].up == Approx(r.motions[0].up));
    }
    // near the zenith it takes over ten times the push it does at 45
    CHECK(r.motions.back().round > 8 * r.motions[2].round);
}

TEST_CASE("bigger bearings stiffen the altitude, wider pads the azimuth") {
    auto r = cl::rocker(7, 5, 120, 900, 150);
    CHECK(cl::rocker(7, 5, 180, 900, 150).motions[0].up > r.motions[0].up);
    CHECK(cl::rocker(7, 5, 120, 900, 250).motions[0].round > r.motions[0].round);
    // a heavier rocker box presses the azimuth pads harder and wants them nearer the centre
    CHECK(cl::rocker(7, 10, 120, 900, 150).matched_pads < r.matched_pads);
}

TEST_CASE("rockers that cannot be") {
    CHECK_THROWS_AS(cl::rocker(0, 5, 120, 900, 150), cl::DesignError);
    CHECK_THROWS_AS(cl::rocker(7, -1, 120, 900, 150), cl::DesignError);
    CHECK_THROWS_AS(cl::rocker(7, 5, 0, 900, 150), cl::DesignError);
    CHECK_THROWS_AS(cl::rocker(7, 5, 120, 900, 150, 1.5), cl::DesignError);
}
