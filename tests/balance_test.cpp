#include "couderline/balance.hpp"

#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"
#include "couderline/units.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

/// An eight inch f/6 tube: heavy at the mirror end, the focuser and finder up at the front.
std::vector<cl::Part> eight() {
    return {{"mirror", 1.8, 40},    {"cell", 1.2, 30},     {"tube", 3.0, 700},
            {"focuser", 0.6, 1200}, {"finder", 0.4, 1250}, {"eyepiece", 0.3, 1230}};
}

}  // namespace

TEST_CASE("where a tube balances") {
    cl::Balance b = cl::balance(eight());
    CHECK_THAT(b.kg, WithinAbs(7.3, 1e-12));
    double moment = 1.8 * 40 + 1.2 * 30 + 3.0 * 700 + 0.6 * 1200 + 0.4 * 1250 + 0.3 * 1230;
    CHECK_THAT(b.centre, WithinRel(moment / 7.3, 1e-12));
}

TEST_CASE("a counterweight to move the balance") {
    auto parts = eight();
    double want = 450;
    double w = cl::counterweight(parts, want, 20);
    CHECK(w > 0);
    parts.push_back({"weight", w, 20});
    CHECK_THAT(cl::balance(parts).centre, WithinAbs(want, 1e-9));
    CHECK_THROWS_AS(cl::counterweight(eight(), 600, 600.5), cl::DesignError);
}

TEST_CASE("bearings big enough to hold a heavy eyepiece") {
    // a 0.5 kg heavier eyepiece 700 mm from the bearings on a 7.3 kg tube at a friction of 0.1
    CHECK_THAT(cl::bearing_radius(7.3, 0.5, 700), WithinAbs(0.5 * 700 / 0.73, 1e-9));
    CHECK_THAT(cl::bearing_radius(7.3, 0.5, 700, 0.2),
               WithinAbs(cl::bearing_radius(7.3, 0.5, 700) / 2, 1e-9));
    CHECK_THAT(cl::shift(eight(), 0.5, 1230),
               WithinRel((7.3 * cl::balance(eight()).centre + 0.5 * 1230) / 7.8 -
                             cl::balance(eight()).centre,
                         1e-12));
    CHECK_THROWS_AS(cl::bearing_radius(0, 0.5, 700), cl::DesignError);
}

TEST_CASE("masses in the units they are weighed in") {
    using cl::units::Kind;
    CHECK_THAT(cl::units::parse("1.2 kg", Kind::mass), WithinAbs(1.2, 1e-12));
    CHECK_THAT(cl::units::parse("500 g", Kind::mass), WithinAbs(0.5, 1e-12));
    CHECK_THAT(cl::units::parse("2 lb", Kind::mass), WithinAbs(0.90718474, 1e-12));
    CHECK_THAT(cl::units::parse("8 oz", Kind::mass), WithinAbs(0.226796185, 1e-12));
    CHECK_THROWS_AS(cl::units::parse("2 in", Kind::mass), cl::InputError);
}

TEST_CASE("tubes that cannot balance") {
    CHECK_THROWS_AS(cl::balance({}), cl::DesignError);
    CHECK_THROWS_AS(cl::balance({{"x", -1, 10}}), cl::DesignError);
}
