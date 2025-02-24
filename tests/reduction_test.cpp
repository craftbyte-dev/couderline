#include "couderline/reduction.hpp"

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

TEST_CASE("a perfect paraboloid reduces to nothing") {
    cl::Mirror m = six();
    auto z = fc::screen(m, 5);
    auto r = fc::reduce(m, z, fc::readings(m, z));
    CHECK_THAT(r.conic, WithinAbs(-1, 1e-9));
    CHECK_THAT(r.pv, WithinAbs(0, 1e-9));
    CHECK_THAT(r.rms, WithinAbs(0, 1e-9));
    CHECK_THAT(r.strehl, WithinAbs(1, 1e-12));
    for (double e : r.error) {
        CHECK_THAT(e, WithinAbs(0, 1e-12));
    }
}

TEST_CASE("a sphere where a paraboloid was wanted") {
    cl::Mirror m = six();
    auto z = fc::screen(m, 6);
    auto r = fc::reduce(m, z, std::vector<double>(6, 0));
    CHECK_THAT(r.conic, WithinAbs(0, 1e-9));
    // the surface left is the sphere's departure, r^4 / 8R^3, whose wavefront at best focus is
    // D / (2048 F^3) peak to valley, 0.264 waves at 550 nm, and the square root of 1/180 of its
    // r^4 term as a root mean square, 0.0788 waves
    CHECK_THAT(r.rms, WithinRel(0.0788, 0.03));
    // zones read at their middles never reach the very centre or edge, so a few zones show less
    // than the whole peak to valley, and more zones close in on it
    CHECK(r.pv < 0.264);
    auto fine = fc::reduce(m, fc::screen(m, 20), std::vector<double>(20, 0));
    CHECK_THAT(fine.pv, WithinRel(0.264, 0.08));
    CHECK(fine.pv > r.pv);
    CHECK_THAT(fine.rms, WithinRel(0.0788, 0.01));
    CHECK_THAT(fine.strehl, WithinAbs(0.78, 0.01));
}

TEST_CASE("an undercorrected mirror, half way to a paraboloid") {
    cl::Mirror m = six();
    auto z = fc::screen(m, 6);
    cl::Mirror half = m;
    half.conic = -0.5;
    auto r = fc::reduce(m, z, fc::readings(half, z));
    CHECK_THAT(r.conic, WithinAbs(-0.5, 1e-9));
    auto sphere = fc::reduce(m, z, std::vector<double>(6, 0));
    // the error goes with the conic left to put in: half of the sphere's
    CHECK_THAT(r.pv, WithinRel(sphere.pv / 2, 1e-6));
    CHECK(r.error.back() < 0);
}

TEST_CASE("a fixed source reads half") {
    cl::Mirror m = six();
    auto z = fc::screen(m, 5);
    cl::Mirror half = m;
    half.conic = -0.5;
    auto moving = fc::reduce(m, z, fc::readings(half, z, fc::Source::moving), fc::Source::moving);
    auto fixed = fc::reduce(m, z, fc::readings(half, z, fc::Source::fixed), fc::Source::fixed);
    CHECK_THAT(fixed.conic, WithinAbs(moving.conic, 1e-9));
    CHECK_THAT(fixed.pv, WithinRel(moving.pv, 1e-9));
}

TEST_CASE("readings that do not match the screen") {
    cl::Mirror m = six();
    auto z = fc::screen(m, 5);
    CHECK_THROWS_AS(fc::reduce(m, z, {0, 0, 0}), cl::InputError);
    auto two = fc::screen(m, 2);
    CHECK_THROWS_AS(fc::reduce(m, two, {0, 0}), cl::InputError);
    CHECK_THROWS_AS(fc::reduce(m, z, fc::readings(m, z), fc::Source::moving, 0), cl::InputError);
}
