#include "couderline/eyepiece.hpp"

#include <vector>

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

TEST_CASE("an eyepiece on a six inch f/8") {
    cl::View v = cl::view(six(), cl::Eyepiece{25});
    CHECK_THAT(v.magnification, WithinAbs(48.768, 1e-9));
    // the exit pupil is the eyepiece over the focal ratio
    CHECK_THAT(v.exit_pupil, WithinAbs(25.0 / 8, 1e-9));
    CHECK_THAT(v.true_field, WithinAbs(50 / 48.768, 1e-9));
}

TEST_CASE("a field stop gives the true field exactly") {
    cl::Eyepiece e{25, 52, 21.6};
    cl::View v = cl::view(six(), e);
    CHECK_THAT(v.true_field, WithinRel(21.6 / 1219.2 * 180 / 3.14159265358979, 1e-9));
}

TEST_CASE("a Barlow doubles the power and halves the field") {
    cl::Eyepiece plain{10};
    cl::Eyepiece barlowed{10, 50, 0, 2};
    CHECK_THAT(cl::view(six(), barlowed).magnification,
               WithinRel(2 * cl::view(six(), plain).magnification, 1e-12));
    CHECK_THAT(cl::view(six(), barlowed).true_field,
               WithinRel(cl::view(six(), plain).true_field / 2, 1e-12));
}

TEST_CASE("the powers worth using") {
    CHECK_THAT(cl::lowest_power(six()), WithinAbs(152.4 / 7, 1e-9));
    CHECK_THAT(cl::lowest_power(six(), 5), WithinAbs(152.4 / 5, 1e-9));
    CHECK_THAT(cl::highest_power(six()), WithinAbs(304.8, 1e-9));
}

TEST_CASE("a set of eyepieces by their exit pupils") {
    // at f/8: 56, 32, 16, 8 and 4 mm wanted, so 55, 32, 15 or 17, 8 and 4
    std::vector<double> set = cl::suggested_set(six());
    REQUIRE(set.size() == 5);
    CHECK(set.front() == 55);
    CHECK(set[1] == 32);
    CHECK(set.back() == 4);
    for (std::size_t i = 1; i < set.size(); ++i) {
        CHECK(set[i] < set[i - 1]);
    }
}

TEST_CASE("eyepieces that cannot be") {
    CHECK_THROWS_AS(cl::view(six(), cl::Eyepiece{0}), cl::DesignError);
    CHECK_THROWS_AS(cl::view(six(), cl::Eyepiece{10, 150}), cl::DesignError);
    CHECK_THROWS_AS(cl::view(six(), cl::Eyepiece{10, 50, 0, 0.5}), cl::DesignError);
    CHECK_THROWS_AS(cl::lowest_power(six(), 12), cl::DesignError);
}
