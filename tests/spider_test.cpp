#include "couderline/spider.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "couderline/error.hpp"

using Catch::Approx;

namespace {
cl::Mirror six() {
    return {152.4, 1219.2};
}
}  // namespace

TEST_CASE("four thin vanes on a six inch") {
    auto c = cl::spider_cost(six(), {4, 0.5}, 0.25);
    double reach = 76.2 * 0.75;
    double clear = 3.14159265358979 * 76.2 * 76.2 * (1 - 0.0625);
    CHECK(c.blocked == Approx(4 * 0.5 * reach / clear));
    CHECK(c.blocked < 0.01);
    CHECK(c.spikes == 4);
    CHECK(c.spread == Approx(152.4 / 0.5));
}

TEST_CASE("an odd number of vanes doubles its spikes") {
    CHECK(cl::spider_cost(six(), {3, 0.5}, 0.25).spikes == 6);
    CHECK(cl::spider_cost(six(), {1, 1}, 0.25).spikes == 2);
    CHECK(cl::spider_cost(six(), {2, 1}, 0.25).spikes == 2);
}

TEST_CASE("curved vanes make no spikes but block the same") {
    auto straight = cl::spider_cost(six(), {3, 1}, 0.25);
    cl::Spider arc{3, 1, true};
    auto curved = cl::spider_cost(six(), arc, 0.25);
    CHECK(curved.spikes == 0);
    CHECK(curved.blocked == Approx(straight.blocked));
}

TEST_CASE("a wider vane blocks more and throws a shorter spike") {
    auto thin = cl::spider_cost(six(), {4, 0.5}, 0.25);
    auto thick = cl::spider_cost(six(), {4, 2}, 0.25);
    CHECK(thick.blocked == Approx(4 * thin.blocked));
    CHECK(thick.spread == Approx(thin.spread / 4));
}

TEST_CASE("spiders that cannot be") {
    CHECK_THROWS_AS(cl::spider_cost(six(), {0, 0.5}, 0.25), cl::DesignError);
    CHECK_THROWS_AS(cl::spider_cost(six(), {4, 0}, 0.25), cl::DesignError);
    CHECK_THROWS_AS(cl::spider_cost(six(), {4, 20}, 0.25), cl::DesignError);
    CHECK_THROWS_AS(cl::spider_cost(six(), {4, 0.5}, 1), cl::DesignError);
}
