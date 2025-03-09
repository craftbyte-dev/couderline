#include "couderline/cell.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE("a mirror's sag on its edge") {
    cl::Mirror m{152.4, 1219.2};
    double sag = cl::edge_sag(m);
    // pyrex, 152.4 by 25.4 mm: 0.78 * 21870 * 0.0762^4 / (63e9 * 0.0254^2) m, 14 nm, which is
    // why a six inch of the usual thickness is content on three points
    CHECK_THAT(sag, WithinAbs(1.415e-5, 1e-7));
    // the sag goes as the fourth power of the diameter over the square of the thickness
    cl::Mirror twice{304.8, 2438.4, -1, 25.4};
    CHECK_THAT(cl::edge_sag(twice), WithinRel(16 * sag, 1e-9));
    cl::Mirror thick{152.4, 1219.2, -1, 50.8};
    CHECK_THAT(cl::edge_sag(thick), WithinRel(sag / 4, 1e-9));
}

TEST_CASE("the figure error a refocus cannot take out") {
    cl::Mirror m{152.4, 1219.2};
    double nu = cl::glass("pyrex").poisson;
    CHECK_THAT(cl::edge_figure_error(m),
               WithinRel(cl::edge_sag(m) * (1 + nu) / (5 + nu) / 4, 1e-12));
    CHECK(cl::edge_figure_error(m) < cl::edge_sag(m));
}

TEST_CASE("the cell a mirror wants") {
    CHECK(cl::cell_for(cl::Mirror{152.4, 1219.2}).points == 3);
    CHECK(cl::cell_for(cl::Mirror{254, 1270}).points == 9);
    CHECK(cl::cell_for(cl::Mirror{406.4, 1828.8, -1, 50}).points == 18);
    CHECK(cl::cell_for(cl::Mirror{762, 3048, -1, 60}).points == 27);
    // a thin ten inch goes up to 18
    cl::Cell thin = cl::cell_for(cl::Mirror{254, 1270, -1, 25});
    CHECK(thin.points == 18);
    CHECK(thin.reason == "a thin 10 inch mirror usually rests on 18 points");
}

TEST_CASE("where the points go") {
    cl::Mirror m{254, 1270};
    auto three = cl::cell_layout(m, 3);
    REQUIRE(three.size() == 3);
    for (const auto& p : three) {
        CHECK_THAT(std::hypot(p.x, p.y), WithinAbs(0.7 * 127, 1e-9));
    }
    auto nine = cl::cell_layout(m, 9);
    REQUIRE(nine.size() == 9);
    // the points balance about the centre, so the mirror's weight is shared
    double sx = 0, sy = 0;
    for (const auto& p : nine) {
        sx += p.x;
        sy += p.y;
    }
    CHECK_THAT(sx, WithinAbs(0, 1e-9));
    CHECK_THAT(sy, WithinAbs(0, 1e-9));
    CHECK(cl::cell_layout(m, 18).size() == 18);
    CHECK(cl::cell_layout(m, 27).size() == 27);
    CHECK_THROWS_AS(cl::cell_layout(m, 6), cl::DesignError);
}
