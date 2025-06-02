#include "couderline/startest.hpp"

#include <cstdio>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "couderline/error.hpp"
#include "couderline/tolerance.hpp"

using Catch::Approx;

namespace {
cl::Mirror six() {
    return {152.4, 1219.2};
}
}  // namespace

TEST_CASE("a six inch f/8 star tested at eight waves") {
    auto t = cl::star_test(six());
    // 8 x 8 waves x 0.00055 mm x 64
    CHECK(t.rack == Approx(2.2528));
    CHECK(t.disc == Approx(2.2528 / 8));
    CHECK(t.rings == 8);
    CHECK(t.eyepiece == Approx(8));
    CHECK(t.power == Approx(152.4));
}

TEST_CASE("the rack goes with the square of the focal ratio") {
    cl::Mirror fast{254, 1016};
    auto a = cl::star_test(fast, 8);
    auto b = cl::star_test(six(), 8);
    CHECK(b.rack / a.rack == Approx(4.0));
    CHECK(cl::star_test(six(), 4).rack == Approx(b.rack / 2));
    // and it is the defocus asked for: d / (8 F^2) is the waves at the wavelength
    CHECK(b.rack / (8 * 64) / 0.00055 == Approx(8));
}

TEST_CASE("a conic away from the one wanted shows on the two sides of focus") {
    cl::Mirror m{254, 1016};
    auto under = cl::spherical_signature(m, -0.5);
    CHECK(under.rfind("under corrected by ", 0) == 0);
    CHECK(under.find("inside focus the outer ring is bright") != std::string::npos);
    auto over = cl::spherical_signature(m, -1.5);
    CHECK(over.rfind("over corrected by ", 0) == 0);
    CHECK(over.find("outside focus the outer ring is bright") != std::string::npos);
    // within a quarter wave the two sides look alike
    CHECK(cl::spherical_signature(m, -0.98).empty());
    double tol = cl::conic_tolerance(m);
    CHECK(cl::spherical_signature(m, -1 + tol * 0.9).empty());
    CHECK_FALSE(cl::spherical_signature(m, -1 + tol * 1.1).empty());
}

TEST_CASE("the amount is the wavefront the conic error leaves") {
    cl::Mirror m{254, 1016};
    double waves = cl::conic_error(m, 0.5) / 0.00055;
    char want[40];
    std::snprintf(want, sizeof want, "%.2f waves", waves);
    CHECK(cl::spherical_signature(m, -0.5).find(want) != std::string::npos);
}

TEST_CASE("star tests that cannot be") {
    CHECK_THROWS_AS(cl::star_test(six(), 0.5), cl::DesignError);
    CHECK_THROWS_AS(cl::star_test(six(), 8, 0), cl::DesignError);
}
