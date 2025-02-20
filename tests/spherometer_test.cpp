#include "couderline/spherometer.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"
#include "couderline/mirror.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE("a radius from a reading") {
    cl::Spherometer s{50};
    // a 50 mm span sunk 0.5127 mm is a 2438 mm curve, a six inch f/8
    CHECK_THAT(s.concave(0.5127), WithinRel(2438.4, 1e-3));
    CHECK_THAT(s.concave(s.reading(2438.4)), WithinRel(2438.4, 1e-12));
}

TEST_CASE("ball feet move the curve by their radius") {
    cl::Spherometer bare{50};
    cl::Spherometer balls{50, 3};
    double depth = 0.5;
    CHECK_THAT(balls.concave(depth), WithinAbs(bare.concave(depth) + 3, 1e-12));
    CHECK_THAT(balls.convex(depth), WithinAbs(bare.concave(depth) - 3, 1e-12));
    CHECK_THAT(balls.concave(balls.reading(2000)), WithinRel(2000, 1e-12));
}

TEST_CASE("reading the gauge finely enough") {
    cl::Spherometer s{50};
    double depth = s.reading(2438.4);
    // a dial read to 0.01 mm leaves the radius uncertain by about 48 mm on a 2.4 m curve
    double off = s.uncertainty(depth, 0.01);
    CHECK_THAT(off, WithinRel(47.5, 0.01));
    // twice the span, a quarter of the error
    cl::Spherometer wide{100};
    CHECK_THAT(wide.uncertainty(wide.reading(2438.4), 0.01), WithinRel(off / 4, 0.01));
}

TEST_CASE("the spherometer agrees with the mirror's sagitta") {
    cl::Mirror m{152.4, 1219.2};
    cl::Spherometer edge{m.radius()};
    CHECK_THAT(edge.reading(m.curvature()), WithinRel(m.sagitta(), 1e-12));
}

TEST_CASE("readings and spherometers that cannot be") {
    CHECK_THROWS_AS(cl::Spherometer{50}.concave(0), cl::DesignError);
    CHECK_THROWS_AS(cl::Spherometer{50}.concave(-0.2), cl::DesignError);
    CHECK_THROWS_AS(cl::Spherometer{0}.concave(0.5), cl::DesignError);
    CHECK_THROWS_AS((cl::Spherometer{50, 60}.concave(0.5)), cl::DesignError);
    CHECK_THROWS_AS(cl::Spherometer{50}.reading(40), cl::DesignError);
    CHECK(cl::Spherometer{50, 49}.convex(50) > 0);
}
