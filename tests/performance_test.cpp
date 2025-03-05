#include "couderline/performance.hpp"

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

TEST_CASE("what a six inch can split") {
    cl::Performance p = cl::performance(six());
    CHECK_THAT(p.dawes, WithinAbs(0.761, 1e-3));
    // 1.22 * 550 nm / 152.4 mm in seconds of arc
    CHECK_THAT(p.rayleigh, WithinAbs(0.908, 1e-3));
    CHECK(p.sparrow < p.rayleigh);
    CHECK(p.dawes < p.rayleigh);
}

TEST_CASE("light and faint stars") {
    cl::Performance p = cl::performance(six());
    CHECK_THAT(p.light_grasp, WithinRel(474, 1e-3));
    CHECK_THAT(p.limiting_magnitude, WithinAbs(13.61, 0.01));
    // twice the aperture, a magnitude and a half fainter
    cl::Performance twelve = cl::performance(cl::Mirror{304.8, 2438.4});
    CHECK_THAT(twelve.limiting_magnitude - p.limiting_magnitude, WithinAbs(1.505, 1e-3));
}

TEST_CASE("the Airy disc at the focus") {
    // 1.22 * 0.55 um * 8: 5.4 um
    CHECK_THAT(cl::performance(six()).airy_radius, WithinAbs(0.005368, 1e-6));
}

TEST_CASE("what a central obstruction costs") {
    cl::Performance clear = cl::performance(six());
    cl::Performance blocked = cl::performance(six(), 0.25);
    CHECK_THAT(clear.peak, WithinAbs(1, 1e-12));
    CHECK_THAT(blocked.peak, WithinAbs(0.8789, 1e-4));
    CHECK_THAT(blocked.contrast_aperture, WithinAbs(114.3, 1e-9));
    CHECK(blocked.light_grasp < clear.light_grasp);
    CHECK(blocked.limiting_magnitude < clear.limiting_magnitude);
    // the resolution limits are those of the aperture, obstructed or not
    CHECK_THAT(blocked.dawes, WithinAbs(clear.dawes, 1e-12));
}

TEST_CASE("performances that cannot be") {
    CHECK_THROWS_AS(cl::performance(six(), 0.7), cl::DesignError);
    CHECK_THROWS_AS(cl::performance(six(), -0.1), cl::DesignError);
    CHECK_THROWS_AS(cl::performance(six(), 0, 100), cl::DesignError);
}
