#include "couderline/report.hpp"

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

TEST_CASE("the six inch's report") {
    cl::Project p = cl::parse_project(cli_test::six_inch);
    std::string r = cl::report(p);
    CHECK(r.starts_with(
        "# Garden six\n\n## The mirror\n\n152.4 mm at f/8.00: a focal length of 1219.2 "
        "mm, a radius of curvature of 2438.4 mm, a conic of -1.00.\n"));
    CHECK(r.find("| #80 | 1.191 | 48 |\n") != std::string::npos);
    CHECK(r.find("the conic must be held between -1.95 and -0.05") != std::string::npos);
    CHECK(r.find("| 5 | 72.2 | 1.009 | 0.181 |\n") != std::string::npos);
    CHECK(r.find("A 38 mm diagonal lights") != std::string::npos);
    CHECK(r.find("a 6 inch mirror usually rests on 3 points.") != std::string::npos);
    CHECK(r.find("| 55 mm | 22 | 6.9 mm |\n") != std::string::npos);
    CHECK(r.find("collimate to 3.66 mm") != std::string::npos);
}

TEST_CASE("a slow small mirror's report says to stop at a sphere") {
    cl::Project p = cl::parse_project("[mirror]\ndiameter = 4 in\nfocal = 40 in\n");
    std::string r = cl::report(p);
    CHECK(r.starts_with("# A telescope mirror\n"));
    CHECK(r.find("polish it spherical and stop") != std::string::npos);
}

TEST_CASE("the design command") {
    auto mirror = cli_test::scratch("design.ini", cli_test::six_inch);
    auto r = cli_test::run({"design", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with("# Garden six\n"));
    auto file = cli_test::scratch("design.md", "");
    CHECK(cli_test::run({"design", mirror, "--out", file}).out ==
          "wrote " + file + ": the design of Garden six\n");
}
