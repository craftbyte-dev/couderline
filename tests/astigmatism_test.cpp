#include "couderline/astigmatism.hpp"

#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "couderline/error.hpp"

using Catch::Approx;
namespace fc = cl::foucault;

namespace {
cl::Mirror six() {
    return {152.4, 1219.2};
}
}  // namespace

TEST_CASE("the wavefront of two radii of curvature") {
    auto m = six();
    double R = m.curvature();
    CHECK(cl::astigmatism_pv(m, 0.2) == Approx(152.4 * 152.4 * 0.2 / (4 * R * R)));
    CHECK(cl::astigmatism_pv(m, -0.2) == cl::astigmatism_pv(m, 0.2));
    // a quarter wave on a six inch f/8 is a difference of about 0.14 mm
    CHECK(cl::astigmatism_tolerance(m) == Approx(0.1408).margin(0.0005));
    CHECK(cl::astigmatism_pv(m, cl::astigmatism_tolerance(m)) == Approx(0.25 * 0.00055));
}

TEST_CASE("a fast mirror is held to far less") {
    cl::Mirror fast{254, 1016};
    CHECK(cl::astigmatism_tolerance(fast) < cl::astigmatism_tolerance(six()) / 3);
}

TEST_CASE("a fixed source reads twice the difference") {
    auto m = six();
    auto moving = cl::astigmatism(m, 0.2, fc::Source::moving);
    auto fixed = cl::astigmatism(m, 0.4, fc::Source::fixed);
    CHECK(fixed.difference == Approx(moving.difference));
    CHECK(fixed.pv == Approx(moving.pv));
    CHECK(moving.rms == Approx(moving.pv / (2 * std::sqrt(6.0))));
    CHECK_FALSE(moving.mirror);
}

TEST_CASE("turning the mirror tells its astigmatism from the stand's") {
    auto m = six();
    // the mirror's own turns with it and changes sign
    auto own = cl::astigmatism(m, 0.3, fc::Source::moving, -0.3);
    CHECK(*own.mirror == Approx(0.3));
    CHECK(*own.stand == Approx(0).margin(1e-12));
    // the stand's stays where it was
    auto stand = cl::astigmatism(m, 0.3, fc::Source::moving, 0.3);
    CHECK(*stand.mirror == Approx(0).margin(1e-12));
    CHECK(*stand.stand == Approx(0.3));
    auto both = cl::astigmatism(m, 0.5, fc::Source::moving, 0.1);
    CHECK(*both.mirror == Approx(0.2));
    CHECK(*both.stand == Approx(0.3));
}

TEST_CASE("differences that cannot be") {
    CHECK_THROWS_AS(cl::astigmatism(six(), std::nan(""), fc::Source::moving), cl::DesignError);
    CHECK_THROWS_AS(cl::astigmatism_tolerance(six(), 0), cl::DesignError);
}
