#include "couderline/measure.hpp"

#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "couderline/error.hpp"

using Catch::Approx;

TEST_CASE("a tape to the null is the radius itself") {
    auto m = cl::from_tape(2440, 2);
    CHECK(m.curvature == 2440);
    CHECK(m.focal() == 1220);
    CHECK(m.uncertainty == 2);
}

TEST_CASE("a source and its image give the focal length by the lens equation") {
    // the centre of curvature is its own image
    auto c = cl::from_conjugates(2438.4, 2438.4, 0);
    CHECK(c.curvature == Approx(2438.4));
    CHECK(c.uncertainty == 0);
    // a distant source images near the focus
    auto far = cl::from_conjugates(50000, 1250, 1);
    CHECK(far.focal() == Approx(50000.0 * 1250 / 51250));
    // the image's distance matters far more than the source's when the source is far
    double sum = 51250;
    double df = std::sqrt(std::pow(1250.0 / sum, 4) + std::pow(50000.0 / sum, 4));
    CHECK(far.uncertainty == Approx(2 * df));
    CHECK(far.uncertainty > 1.8);
}

TEST_CASE("the sun's image gives the focal length to about two percent") {
    auto s = cl::from_sun(11.35, 0);
    CHECK(s.focal() == Approx(11.35 / 0.009305));
    CHECK(s.uncertainty / s.curvature == Approx(cl::sun_spread));
    // a reading's own error adds to the sun's
    CHECK(cl::from_sun(11.35, 0.2).uncertainty > s.uncertainty);
}

TEST_CASE("the sagitta still to grind") {
    cl::Mirror m{152.4, 1219.2};
    CHECK(cl::sagitta_to_go(m, m.curvature()) == Approx(0).margin(1e-12));
    // a curve still too long is too shallow: there is more to grind
    double longer = cl::sagitta_to_go(m, 2600);
    CHECK(longer > 0);
    CHECK(longer == Approx(m.sagitta() - (2600 - std::sqrt(2600.0 * 2600 - 76.2 * 76.2))));
    // ground past the radius wanted, it is already too deep
    CHECK(cl::sagitta_to_go(m, 2300) < 0);
}

TEST_CASE("measurements that cannot be") {
    CHECK_THROWS_AS(cl::from_tape(0, 1), cl::DesignError);
    CHECK_THROWS_AS(cl::from_tape(2400, -1), cl::DesignError);
    CHECK_THROWS_AS(cl::from_conjugates(-5, 1200, 1), cl::DesignError);
    CHECK_THROWS_AS(cl::from_conjugates(5000, 0, 1), cl::DesignError);
    CHECK_THROWS_AS(cl::from_sun(0, 0.1), cl::DesignError);
    cl::Mirror m{152.4, 1219.2};
    CHECK_THROWS_AS(cl::sagitta_to_go(m, 70), cl::DesignError);
}

TEST_CASE("every way of measuring refuses a reading finer than nothing") {
    CHECK_THROWS_AS(cl::from_conjugates(5000, 1300, -1), cl::DesignError);
    CHECK_THROWS_AS(cl::from_sun(11, -0.1), cl::DesignError);
}
