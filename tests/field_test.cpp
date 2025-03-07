#include "couderline/field.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE("the coma free field grows as the cube of the focal ratio") {
    cl::Field f8 = cl::field(cl::Mirror{152.4, 1219.2});
    cl::Field f4 = cl::field(cl::Mirror{152.4, 609.6});
    CHECK_THAT(f8.coma_free / f4.coma_free, WithinRel(8, 1e-9));
    // 2 * 2.44 * 0.00055 * 16 / 3 * F^3: 7.33 mm at f/8
    CHECK_THAT(f8.coma_free, WithinAbs(2 * 2.44 * 0.00055 * 16.0 / 3 * 512, 1e-9));
}

TEST_CASE("the coma free field on the sky") {
    cl::Mirror m{152.4, 1219.2};
    cl::Field f = cl::field(m);
    CHECK_THAT(f.coma_free_arcmin, WithinRel(f.coma_free / 1219.2 * 3437.7468, 1e-6));
}

TEST_CASE("a star drawn out by coma") {
    cl::Mirror m{152.4, 609.6};
    CHECK_THAT(cl::coma_length(m, 0), WithinAbs(0, 1e-15));
    // at f/4, 3 * 10 / 256 mm, 0.117 mm ten millimetres out
    CHECK_THAT(cl::coma_length(m, 10), WithinAbs(30.0 / 256, 1e-12));
    // at the coma free field's edge it is the Airy disc's diameter
    double r = cl::field(m).coma_free / 2;
    CHECK_THAT(cl::coma_length(m, r), WithinRel(2.44 * 0.00055 * 4, 1e-9));
}

TEST_CASE("depth of focus and a flat field") {
    cl::Field f = cl::field(cl::Mirror{152.4, 1219.2});
    CHECK_THAT(f.depth_of_focus, WithinAbs(2 * 0.00055 * 64, 1e-12));
    CHECK_THAT(f.flat, WithinRel(2 * std::sqrt(2 * 1219.2 * 0.0704), 1e-9));
    CHECK(f.flat > f.coma_free);
}

TEST_CASE("fields that cannot be") {
    CHECK_THROWS_AS(cl::field(cl::Mirror{152.4, 1219.2}, 50), cl::DesignError);
    CHECK_THROWS_AS(cl::coma_length(cl::Mirror{152.4, 1219.2}, -1), cl::DesignError);
}
