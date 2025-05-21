#include "couderline/sag.hpp"

#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "couderline/error.hpp"

using Catch::Approx;

namespace {
cl::Mirror six() {
    return {152.4, 1219.2};
}
}  // namespace

TEST_CASE("the best sphere of a paraboloid is longer by a quarter of r squared over R") {
    auto m = six();
    double a = m.radius();
    double R = m.curvature();
    CHECK(cl::best_sphere_curvature(m) == Approx(R + a * a / (4 * R)).epsilon(1e-9));
}

TEST_CASE("a sphere is its own best sphere") {
    auto m = six();
    m.conic = 0;
    CHECK(cl::best_sphere_curvature(m) == Approx(m.curvature()).epsilon(1e-12));
    for (const auto& p : cl::sag_table(m, 8)) {
        CHECK(std::abs(p.departure) < 1e-12);
        CHECK(std::abs(p.from_best) < 1e-12);
    }
}

TEST_CASE("the departure from the best sphere is nothing at the centre and the edge") {
    auto m = six();
    CHECK(cl::from_best_sphere(m, 0) == Approx(0).margin(1e-15));
    CHECK(cl::from_best_sphere(m, m.radius()) == Approx(0).margin(1e-12));
}

TEST_CASE("a paraboloid's deepest departure from the best sphere is at 0.707 of the edge") {
    auto m = six();
    auto rows = cl::sag_table(m, 100);
    std::size_t deepest = 0;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (std::abs(rows[i].from_best) > std::abs(rows[deepest].from_best)) {
            deepest = i;
        }
    }
    CHECK(rows[deepest].r / m.radius() == Approx(0.707).margin(0.011));
    // a quarter of the departure at the edge from the centre's sphere
    CHECK(std::abs(rows[deepest].from_best) == Approx(m.best_sphere_departure()).epsilon(0.002));
    // and the glass comes off the middle zones, so the surface is below the sphere there
    CHECK(rows[deepest].from_best < 0);
}

TEST_CASE("the table runs from the centre to the edge") {
    auto m = six();
    auto rows = cl::sag_table(m, 4);
    REQUIRE(rows.size() == 5);
    CHECK(rows.front().r == 0);
    CHECK(rows.front().surface == 0);
    CHECK(rows.back().r == Approx(76.2));
    CHECK(rows.back().surface == Approx(76.2 * 76.2 / (2 * 2438.4)).epsilon(1e-12));
    CHECK(rows.back().sphere == Approx(m.sagitta()).epsilon(1e-12));
    CHECK(rows.back().departure == Approx(m.departure(m.radius())));
    for (std::size_t i = 1; i < rows.size(); ++i) {
        CHECK(rows[i].surface > rows[i - 1].surface);
        CHECK(rows[i].departure >= rows[i - 1].departure);
    }
}

TEST_CASE("a sag table wants a sensible number of steps") {
    CHECK_THROWS_AS(cl::sag_table(six(), 0), cl::DesignError);
    CHECK_THROWS_AS(cl::sag_table(six(), 201), cl::DesignError);
}
