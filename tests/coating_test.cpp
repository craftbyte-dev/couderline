#include "couderline/coating.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"
#include "couderline/field.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE("coats by name") {
    CHECK_THAT(cl::coating("Aluminium").reflect, WithinAbs(0.88, 1e-12));
    CHECK(cl::coating("aluminum").name == "aluminium");
    CHECK(cl::coating("enhanced").reflect > cl::coating("aluminium").reflect);
    CHECK_THROWS_AS(cl::coating("gold"), cl::InputError);
}

TEST_CASE("what reaches the eye") {
    const auto& al = cl::coating("aluminium");
    // 0.88 squared, less the 6 percent a quarter obstruction blocks, through an eyepiece
    double t = cl::throughput(al, al, 0.25);
    CHECK_THAT(t, WithinAbs(0.88 * 0.88 * (1 - 0.0625) * 0.95, 1e-12));
    CHECK_THAT(cl::magnitude_loss(t), WithinAbs(-2.5 * std::log10(t), 1e-12));
    const auto& enh = cl::coating("enhanced");
    CHECK(cl::throughput(enh, enh, 0.25) > t);
    // testing on bare glass gets a few thousandths of the light through two mirrors
    const auto& bare = cl::coating("bare");
    CHECK(cl::magnitude_loss(cl::throughput(bare, al, 0.25)) > 3);
}

TEST_CASE("when to recoat") {
    // aluminium losing 1.5 percent a year is at 90 percent of new after about 7 years
    CHECK_THAT(cl::years_until(cl::coating("aluminium")), WithinAbs(6.97, 0.01));
    CHECK(cl::years_until(cl::coating("silver")) < cl::years_until(cl::coating("aluminium")));
    CHECK_THROWS_AS(cl::years_until(cl::coating("bare")), cl::DesignError);
    CHECK_THROWS_AS(cl::years_until(cl::coating("aluminium"), 1.2), cl::DesignError);
}

TEST_CASE("collimating to the coma free field") {
    cl::Mirror f4{254, 1016};
    cl::Mirror f8{152.4, 1219.2};
    CHECK_THAT(cl::collimation_tolerance(f8), WithinRel(cl::field(f8).coma_free / 2, 1e-12));
    // a fast mirror must be collimated far more closely
    CHECK(cl::collimation_tolerance(f4) < cl::collimation_tolerance(f8) / 7);
}

TEST_CASE("throughputs that cannot be") {
    const auto& al = cl::coating("aluminium");
    CHECK_THROWS_AS(cl::throughput(al, al, 1.2), cl::DesignError);
    CHECK_THROWS_AS(cl::throughput(al, al, 0.2, 0), cl::DesignError);
    CHECK_THROWS_AS(cl::magnitude_loss(0), cl::DesignError);
}
