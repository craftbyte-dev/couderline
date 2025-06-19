#include "couderline/mtf.hpp"

#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "couderline/error.hpp"

using Catch::Approx;

namespace {
constexpr double pi = 3.14159265358979323846;

// the clear circular aperture's MTF in closed form
double clear(double v) {
    return 2 / pi * (std::acos(v) - v * std::sqrt(1 - v * v));
}
}  // namespace

TEST_CASE("two circles' overlap") {
    CHECK(cl::circle_overlap(1, 1, 0) == Approx(pi));
    CHECK(cl::circle_overlap(1, 1, 2) == 0);
    CHECK(cl::circle_overlap(1, 0.3, 0.5) == Approx(pi * 0.09));
    // two unit circles a radius apart share 2pi/3 - sqrt(3)/2
    CHECK(cl::circle_overlap(1, 1, 1) == Approx(2 * pi / 3 - std::sqrt(3.0) / 2));
    CHECK(cl::circle_overlap(1, 0.5, 1.2) == Approx(cl::circle_overlap(0.5, 1, 1.2)));
}

TEST_CASE("a clear aperture's MTF is the closed form") {
    for (double v : {0.05, 0.2, 0.5, 0.75, 0.95}) {
        CHECK(cl::mtf(v, 0) == Approx(clear(v)).epsilon(1e-12));
    }
    CHECK(cl::mtf(0, 0.3) == 1);
    CHECK(cl::mtf(1, 0.3) == 0);
}

TEST_CASE("an obstruction lowers the middle frequencies and lifts the highest") {
    double e = 0.33;
    CHECK(cl::mtf(0.2, e) < cl::mtf(0.2, 0));
    CHECK(cl::mtf(0.35, e) < cl::mtf(0.35, 0));
    CHECK(cl::mtf(0.9, e) > cl::mtf(0.9, 0));
    // past (1 + e) / 2 the hole no longer meets the shifted disc: only the discs' overlap counts
    double v = 0.8;
    CHECK(cl::mtf(v, e) == Approx(clear(v) / (1 - e * e)).epsilon(1e-12));
}

TEST_CASE("Shannon's rule takes most at half the cutoff") {
    CHECK(cl::aberration_factor(0.5, 0.18) == Approx(0).margin(1e-12));
    CHECK(cl::aberration_factor(0.5, 0.07) == Approx(1 - std::pow(0.07 / 0.18, 2)));
    CHECK(cl::aberration_factor(0.25, 0.07) > cl::aberration_factor(0.5, 0.07));
    CHECK(cl::aberration_factor(0.5, 0) == 1);
    CHECK_THROWS_AS(cl::aberration_factor(0.5, -0.1), cl::DesignError);
}

TEST_CASE("the curve runs to the cutoff on the sky") {
    auto curve = cl::mtf_curve(152.4, 550, 0.25, 0.05, 10);
    REQUIRE(curve.size() == 11);
    CHECK(curve.front().clear == 1);
    CHECK(curve.back().obstructed == 0);
    // D / lambda radians to arcseconds: 152.4 mm at 550 nm is 1.34 cycles an arcsecond
    CHECK(curve.back().per_arcsecond == Approx(152.4 / 550e-6 / 206264.80624709636).epsilon(1e-9));
    for (const auto& p : curve) {
        CHECK(p.figured <= p.obstructed + 1e-12);
    }
    CHECK_THROWS_AS(cl::mtf_curve(152.4, 550, 0.25, 0, 1), cl::DesignError);
    CHECK_THROWS_AS(cl::mtf(0.4, 1), cl::DesignError);
}

TEST_CASE("an MTF curve wants an aperture and a wavelength") {
    CHECK_THROWS_AS(cl::mtf_curve(0, 550, 0.2, 0, 10), cl::DesignError);
    CHECK_THROWS_AS(cl::mtf_curve(152.4, 0, 0.2, 0, 10), cl::DesignError);
}
