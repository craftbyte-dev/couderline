#include "couderline/diagonal.hpp"

#include <cmath>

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

TEST_CASE("the smallest diagonal, lighting only the centre") {
    // 152.4 mm at f/8 with the diagonal 150 mm from the focus: 152.4 * 150 / 1219.2, 18.75 mm
    cl::Diagonal d = cl::size_diagonal(six(), 150);
    CHECK_THAT(d.minor, WithinAbs(18.75, 1e-9));
    CHECK_THAT(d.field, WithinAbs(0, 1e-9));
    CHECK_THAT(d.major(), WithinRel(18.75 * std::sqrt(2.0), 1e-12));
    // a quarter of the minor axis over the focal ratio
    CHECK_THAT(d.offset, WithinRel(18.75 / (4 * 8), 1e-9));
}

TEST_CASE("a fully lit field takes a bigger diagonal") {
    cl::Diagonal d = cl::size_diagonal(six(), 150, 12);
    CHECK_THAT(d.minor, WithinAbs(12 + 140.4 * 150 / 1219.2, 1e-9));
    CHECK_THAT(d.field, WithinAbs(12, 1e-9));
    CHECK(d.minor > cl::size_diagonal(six(), 150).minor);
    CHECK_THAT(cl::lit_field(six(), 150, d.minor), WithinAbs(12, 1e-9));
}

TEST_CASE("a stock diagonal and the field it lights") {
    cl::Diagonal d = cl::stock_diagonal(six(), 150, 12);
    // 29.3 mm wanted, so the 32 mm one, lighting more than asked
    CHECK(d.minor == 32);
    CHECK(d.field > 12);
    CHECK_THAT(cl::obstruction(six(), d), WithinRel(32 / 152.4, 1e-12));
    CHECK_THAT(cl::obstruction_area(six(), d), WithinRel(std::pow(32 / 152.4, 2), 1e-12));
}

TEST_CASE("a small diagonal lights nothing fully") {
    CHECK_THAT(cl::lit_field(six(), 150, 10), WithinAbs(0, 1e-12));
}

TEST_CASE("diagonals that cannot be") {
    CHECK_THROWS_AS(cl::size_diagonal(six(), 0), cl::DesignError);
    CHECK_THROWS_AS(cl::size_diagonal(six(), 700), cl::DesignError);
    CHECK_THROWS_AS(cl::size_diagonal(six(), 150, 160), cl::DesignError);
    cl::Mirror fast{300, 600};
    CHECK_THROWS_AS(cl::size_diagonal(fast, 290, 100), cl::DesignError);
    cl::Mirror huge{1000, 3000};
    CHECK_THROWS_AS(cl::stock_diagonal(huge, 500, 100), cl::DesignError);
}

TEST_CASE("a big Dobsonian's diagonal is sold too") {
    // a 24 inch f/3.6 with a 14 inch throw lighting 20 mm wants 20 + 589.6 * 355.6 / 2194.6, 115.5
    // mm, past the last metric size: the 5 inch one
    cl::Mirror big{609.6, 2194.6};
    cl::Diagonal d = cl::stock_diagonal(big, 355.6, 20);
    CHECK(d.minor == 127);
    CHECK(d.field >= 20);
    CHECK(cl::stock_diagonal(big, 355.6, 15).minor == 114);
}
