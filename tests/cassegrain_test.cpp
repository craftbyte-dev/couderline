#include "couderline/cassegrain.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE("a classical Cassegrain of eight inches") {
    // a 200 mm f/3 primary made f/12 with the focus 150 mm behind it
    cl::TwoMirror t = cl::cassegrain(200, 600, 2400, 150, cl::Cassegrain::classical);
    CHECK_THAT(t.magnification, WithinAbs(4, 1e-12));
    CHECK_THAT(t.spacing, WithinAbs((4 * 600 - 150) / 5.0, 1e-9));
    CHECK_THAT(t.inside, WithinAbs(150, 1e-9));
    CHECK_THAT(t.to_focus, WithinAbs(600, 1e-9));
    // the secondary images the primary's focus four times as far off
    CHECK_THAT(t.to_focus / t.inside, WithinRel(t.magnification, 1e-12));
    CHECK_THAT(t.primary_conic, WithinAbs(-1, 1e-12));
    CHECK_THAT(t.secondary_conic, WithinAbs(-25.0 / 9, 1e-12));
    CHECK_THAT(t.obstruction, WithinAbs(0.25, 1e-9));
}

TEST_CASE("the same layout as a Dall-Kirkham and a Pressman-Camichel") {
    cl::TwoMirror dk = cl::cassegrain(200, 600, 2400, 150, cl::Cassegrain::dall_kirkham);
    CHECK_THAT(dk.secondary_conic, WithinAbs(0, 1e-15));
    // an ellipsoid between the sphere and the paraboloid
    CHECK_THAT(dk.primary_conic, WithinAbs(-1 + 0.25 * 27.0 / 64 * 25.0 / 9, 1e-12));
    CHECK(dk.primary_conic > -1);
    CHECK(dk.primary_conic < 0);
    cl::TwoMirror pc = cl::cassegrain(200, 600, 2400, 150, cl::Cassegrain::pressman_camichel);
    CHECK_THAT(pc.primary_conic, WithinAbs(0, 1e-15));
    // a spherical primary leaves the secondary more to correct than a Dall-Kirkham's ellipsoid:
    // an oblate ellipsoid, its conic above nothing, so the secondaries run classical, Dall-Kirkham,
    // Pressman-Camichel
    CHECK(pc.secondary_conic > dk.secondary_conic);
    CHECK_THAT(pc.secondary_conic, WithinAbs(64.0 / (0.25 * 27) - 25.0 / 9, 1e-9));
    cl::TwoMirror classical = cl::cassegrain(200, 600, 2400, 150, cl::Cassegrain::classical);
    CHECK(classical.secondary_conic < dk.secondary_conic);
}

TEST_CASE("every kind meets the condition for no spherical aberration") {
    for (auto kind : {cl::Cassegrain::classical, cl::Cassegrain::dall_kirkham,
                      cl::Cassegrain::pressman_camichel}) {
        cl::TwoMirror t = cl::cassegrain(250, 1000, 5000, 200, kind);
        double m = t.magnification;
        double lhs = (t.primary_conic + 1) * std::pow(m, 3);
        double rhs = t.height_ratio * std::pow(m - 1, 3) *
                     (t.secondary_conic + std::pow((m + 1) / (m - 1), 2));
        CHECK_THAT(lhs, WithinAbs(rhs, 1e-9));
    }
}

TEST_CASE("a field widens the secondary") {
    cl::TwoMirror axial = cl::cassegrain(200, 600, 2400, 150, cl::Cassegrain::classical);
    cl::TwoMirror wide = cl::cassegrain(200, 600, 2400, 150, cl::Cassegrain::classical, 20);
    CHECK_THAT(wide.secondary_diameter - axial.secondary_diameter,
               WithinAbs(20 * 450.0 / 2400, 1e-9));
}

TEST_CASE("kinds by name, and layouts that cannot be") {
    CHECK(cl::cassegrain_kind("DK") == cl::Cassegrain::dall_kirkham);
    CHECK(cl::cassegrain_kind("Classical") == cl::Cassegrain::classical);
    CHECK_THROWS_AS(cl::cassegrain_kind("schmidt"), cl::InputError);
    CHECK_THROWS_AS(cl::cassegrain(200, 600, 700, 150, cl::Cassegrain::classical), cl::DesignError);
    CHECK_THROWS_AS(cl::cassegrain(200, 600, 2400, 3000, cl::Cassegrain::classical),
                    cl::DesignError);
    CHECK_THROWS_AS(cl::cassegrain(200, 150, 2400, 150, cl::Cassegrain::classical),
                    cl::DesignError);
}
