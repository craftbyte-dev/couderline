#include "couderline/tolerance.hpp"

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

TEST_CASE("the error a conic gives") {
    cl::Mirror m = six();
    // a sphere: 152.4 / (2048 * 512), 145 nm, a little over a quarter wave
    CHECK_THAT(cl::conic_error(m, 1), WithinRel(1.4534e-4, 1e-3));
    CHECK_THAT(cl::conic_error(m, -0.5), WithinRel(cl::conic_error(m, 1) / 2, 1e-12));
    CHECK_THAT(cl::conic_tolerance(m), WithinRel(0.946, 1e-3));
}

TEST_CASE("when a sphere will do") {
    // a six inch at f/8 is just short of it; at f/9 a sphere is good enough
    CHECK_FALSE(cl::sphere_will_do(six()));
    CHECK(cl::sphere_will_do(cl::Mirror{152.4, 152.4 * 9}));
    // a four inch at f/10 easily
    CHECK(cl::sphere_will_do(cl::Mirror{101.6, 1016}));
    CHECK_FALSE(cl::sphere_will_do(cl::Mirror{254, 1143}));
}

TEST_CASE("each zone's tolerance") {
    cl::Mirror m = six();
    // the Airy radius at f/8 is 5.4 um; at the edge that allows 5.4 um * 2438 / 76 of focus
    CHECK_THAT(cl::zone_tolerance(m, 76.2), WithinRel(1.22 * 550e-6 * 8 * 2438.4 / 76.2, 1e-12));
    CHECK(cl::zone_tolerance(m, 20) > 3 * cl::zone_tolerance(m, 76.2));
    CHECK_THAT(cl::zone_tolerance(m, 50, 550, fc::Source::fixed),
               WithinRel(2 * cl::zone_tolerance(m, 50), 1e-12));
    CHECK_THROWS_AS(cl::zone_tolerance(m, 0), cl::DesignError);
}

TEST_CASE("a finished mirror and an unfinished one") {
    cl::Mirror m = six();
    auto z = fc::screen(m, 6);
    auto good = cl::judge(m, fc::reduce(m, z, fc::readings(m, z)));
    CHECK(good.rayleigh);
    CHECK(good.marechal);
    CHECK(good.zones_out.empty());
    CHECK(good.advice.starts_with("within every tolerance"));

    cl::Mirror sphere = m;
    sphere.conic = 0;
    auto under = cl::judge(m, fc::reduce(m, z, fc::readings(sphere, z)));
    CHECK_FALSE(under.marechal);
    CHECK(under.advice.starts_with("undercorrected, a conic of 0.00 where -1.00 is wanted"));

    cl::Mirror hyper = m;
    hyper.conic = -2.2;
    auto over = cl::judge(m, fc::reduce(m, z, fc::readings(hyper, z)));
    CHECK(over.advice.starts_with("overcorrected"));
}

TEST_CASE("a zone out where the conic is right") {
    cl::Mirror m = six();
    auto z = fc::screen(m, 6);
    auto r = fc::readings(m, z);
    r[4] += 0.6;
    auto v = cl::judge(m, fc::reduce(m, z, r));
    REQUIRE_FALSE(v.zones_out.empty());
    CHECK(v.zones_out.front() == 5);
}

TEST_CASE("readings taken with the other source") {
    cl::Mirror m = six();
    auto z = fc::screen(m, 6);
    // a fixed source's readings reduced as if the source had moved: a conic of -2
    auto fixed = fc::reduce(m, z, fc::readings(m, z, fc::Source::fixed), fc::Source::moving);
    CHECK_THAT(fixed.conic, WithinAbs(-2, 1e-9));
    CHECK(cl::source_hint(m, fixed, fc::Source::moving) ==
          "a conic twice the one wanted: were these readings taken with a fixed source?");
    // the other way round halves it
    auto moving = fc::reduce(m, z, fc::readings(m, z, fc::Source::moving), fc::Source::fixed);
    CHECK_THAT(moving.conic, WithinAbs(-0.5, 1e-9));
    CHECK(cl::source_hint(m, moving, fc::Source::fixed).find("moving source?") !=
          std::string::npos);
    // a mirror merely undercorrected says nothing of the sort
    cl::Mirror under = m;
    under.conic = -0.7;
    CHECK(cl::source_hint(m, fc::reduce(m, z, fc::readings(under, z)), fc::Source::moving).empty());
    CHECK(cl::source_hint(m, fc::reduce(m, z, fc::readings(m, z)), fc::Source::moving).empty());
    // a sphere wanted has no twice to tell apart
    cl::Mirror sphere = m;
    sphere.conic = 0;
    CHECK(cl::source_hint(sphere, fixed, fc::Source::moving).empty());
}
