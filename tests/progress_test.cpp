#include "couderline/progress.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "cli_support.hpp"
#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;

TEST_CASE("dates as day numbers and back") {
    CHECK(cl::day_number("1970-01-01") == 0);
    CHECK(cl::day_number("2025-04-20") == 20198);
    CHECK(cl::day_number("2024-02-29").has_value());
    CHECK_FALSE(cl::day_number("2025-02-29").has_value());
    CHECK_FALSE(cl::day_number("2025-13-01").has_value());
    CHECK_FALSE(cl::day_number("second night").has_value());
    CHECK_FALSE(cl::day_number("2025-4-20").has_value());
    for (long d : {0L, 20198L, 11016L, 20513L, -1L}) {
        CHECK(cl::day_number(cl::date_of(d)) == d);
    }
    CHECK(cl::date_of(20198) == "2025-04-20");
}

TEST_CASE("a figure closing on the paraboloid") {
    // -0.55 to -0.88 in fourteen days is 0.0236 a day; 0.07 more to go at that rate is three days
    cl::Progress p = cl::progress({{20176, -0.55}, {20190, -0.88}}, -1);
    CHECK(p.way == cl::Progress::Way::closing);
    CHECK_THAT(p.per_day, WithinAbs(-0.33 / 14, 1e-12));
    CHECK(p.arrives == 20190 + 3);
    CHECK(cl::progress({{20176, -0.55}, {20190, -0.97}}, -1).arrives == 20190);
}

TEST_CASE("a figure wandering, or standing still") {
    CHECK(cl::progress({{1, -0.9}, {5, -0.7}}, -1).way == cl::Progress::Way::wandering);
    CHECK(cl::progress({{1, -0.7}, {5, -0.7}}, -1).way == cl::Progress::Way::still);
    CHECK_THROWS_AS(cl::progress({{1, -0.7}}, -1), cl::DesignError);
    CHECK_THROWS_AS(cl::progress({{5, -0.7}, {5, -0.8}}, -1), cl::DesignError);
}

TEST_CASE("reduce says when the figure should arrive") {
    auto mirror = cli_test::scratch("prog.ini", cli_test::six_inch);
    auto sheet = cli_test::scratch("prog.csv",
                                   "zone,2025-03-29,2025-04-05\n1,0,0\n2,0,0.143\n3,0,0.265\n"
                                   "4,0,0.385\n5,0,0.504\n");
    auto r = cli_test::run({"reduce", mirror, sheet, "--all"});
    // from a sphere to half way in a week: the other half in another week
    CHECK(
        r.out.ends_with("at the rate of the last two nights the conic arrives about 2025-04-12\n"));
    auto back = cli_test::scratch("prog2.csv",
                                  "zone,2025-03-29,2025-04-05\n1,0,0\n2,0.143,0\n3,0.265,0\n"
                                  "4,0.385,0\n5,0.504,0\n");
    auto w = cli_test::run({"reduce", mirror, back, "--all"});
    CHECK(w.out.ends_with(
        "the last night moved the conic away from the one wanted: check the strokes\n"));
}
