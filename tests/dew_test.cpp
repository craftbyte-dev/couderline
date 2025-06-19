#include "couderline/dew.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "couderline/error.hpp"

using Catch::Approx;

TEST_CASE("saturated air is at its dew point") {
    CHECK(cl::dew_point(10, 100) == Approx(10));
}

TEST_CASE("the dew point by Magnus's formula") {
    // tables give a dew point of 10.1 C for 20 C at 53%, and 4.7 C for 10 C at 70%
    CHECK(cl::dew_point(20, 53) == Approx(10.1).margin(0.1));
    CHECK(cl::dew_point(10, 70) == Approx(4.8).margin(0.1));
    // a frost point lies a little above where a dew point over water would
    CHECK(cl::dew_point(-5, 80) == Approx(-7.0).margin(0.1));
    // and saturated air below freezing reaches the frost point first
    CHECK(cl::dew_point(-5, 100) < -4.4);
}

TEST_CASE("humidity undoes the dew point") {
    for (double air : {-10.0, 0.5, 8.0, 25.0}) {
        for (double rh : {30.0, 65.0, 95.0}) {
            CHECK(cl::humidity(air, cl::dew_point(air, rh)) == Approx(rh).epsilon(1e-9));
        }
    }
    CHECK_THROWS_AS(cl::humidity(5, 7), cl::DesignError);
}

TEST_CASE("a heater only works when the surface would reach the dew point") {
    double a = cl::diagonal_area(38);
    CHECK(cl::heater_watts(a, 10, 2, 2, cl::in_the_tube) == 0);
    // a surface 3 C below the air, the dew point 1 below it, held 2 above the dew point
    double w = cl::heater_watts(a, 10, 9, 2, cl::sees_the_sky);
    CHECK(w == Approx(cl::surface_loss * a * 1e-6 * 4 / cl::strip_coupling));
    // about what a strip for a small diagonal is rated at
    CHECK(w > 0.4);
    CHECK(w < 2);
}

TEST_CASE("the areas heated") {
    CHECK(cl::lens_area(50) == Approx(1963.495).epsilon(1e-6));
    CHECK(cl::diagonal_area(38) ==
          Approx(2 * 3.14159265358979 * 19 * 19 * 1.41421356).epsilon(1e-6));
}

TEST_CASE("weather that cannot be") {
    CHECK_THROWS_AS(cl::dew_point(10, 0), cl::DesignError);
    CHECK_THROWS_AS(cl::dew_point(10, 101), cl::DesignError);
    CHECK_THROWS_AS(cl::dew_point(70, 50), cl::DesignError);
    CHECK_THROWS_AS(cl::heater_watts(0, 10, 9, 2, 3), cl::DesignError);
    CHECK_THROWS_AS(cl::lens_area(-1), cl::DesignError);
}

TEST_CASE("a diagonal must have a size to heat") {
    CHECK_THROWS_AS(cl::diagonal_area(0), cl::DesignError);
}
