#include "couderline/worksheet.hpp"

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"
#include "couderline/error.hpp"
#include "couderline/readings.hpp"

TEST_CASE("a night's test sheet") {
    cl::Project p = cl::parse_project(cli_test::six_inch);
    std::string s = cl::worksheet(p, 3, "2025-04-20");
    CHECK(s.starts_with(
        "# Foucault test, Garden six\n\n152.4 mm f/8.00, a conic of -1.00. The source "
        "moves with the knife;"));
    CHECK(s.find("Night: 2025-04-20 ") != std::string::npos);
    CHECK(s.find("| zone | middle | expected | tolerance | reading 1 | reading 2 | reading 3 |\n"
                 "|---|---|---|---|---|---|---|\n") != std::string::npos);
    CHECK(s.find("| 5 | 72.2 | 1.009 | 0.181 |  |  |  |\n") != std::string::npos);
    CHECK(cl::worksheet(p, 1).find("Night: ____________") != std::string::npos);
    CHECK_THROWS_AS(cl::worksheet(p, 0), cl::DesignError);
}

TEST_CASE("a blank readings sheet reads back once filled") {
    cl::Project p = cl::parse_project(cli_test::six_inch);
    std::string blank = cl::blank_readings(p, 2, "first light");
    CHECK(blank.starts_with("zone,first light\n1,\n1,\n2,\n"));
    // fill each blank as a tester would, and it reads back
    std::string filled = blank;
    for (auto at = filled.find(",\n"); at != std::string::npos; at = filled.find(",\n", at + 4)) {
        filled.insert(at + 1, "0.5");
    }
    auto sessions = cl::foucault::parse_readings(filled, 5);
    CHECK(sessions.front().label == "first light");
    CHECK(sessions.front().count.front() == 2);
}

TEST_CASE("the worksheet command") {
    auto mirror = cli_test::scratch("sheet.ini", cli_test::six_inch);
    auto md = cli_test::run({"worksheet", mirror, "--readings", "2"});
    CHECK(md.status == cl::cli::ok);
    CHECK(md.out.find("| reading 2 |\n") != std::string::npos);
    auto csv = cli_test::run({"worksheet", mirror, "--csv", "--night", "april"});
    CHECK(csv.out.starts_with("zone,april\n1,\n1,\n1,\n2,\n"));
    CHECK(cli_test::run({"worksheet", mirror, "--readings", "2.5"}).status == cl::cli::usage);
    CHECK(cli_test::run({"worksheet", mirror, "--readings", "12"}).status == cl::cli::failed);
}
