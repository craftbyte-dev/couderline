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
    CHECK(s.find("\n## Astigmatism\n\n") != std::string::npos);
    CHECK(s.find("The two must agree within 0.14 mm for under a quarter wave.") !=
          std::string::npos);
    CHECK(s.find("| as it stands |  |  |  |\n| turned a quarter |  |  |  |\n") !=
          std::string::npos);
    CHECK(s.find("On a star, with an eyepiece of about 8 mm: rack 2.25 mm in and 2.25 mm out of "
                 "focus.\nThe two discs should look alike, with 8 rings each.\n") !=
          std::string::npos);
    CHECK(s.ends_with("Inside: ____________________    Outside: ____________________\n"));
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
    CHECK(cli_test::run({"worksheet", mirror, "--readings", "12"}).status == cl::cli::usage);
}

TEST_CASE("a fixed source's sheet allows twice the difference") {
    cl::Project moving = cl::parse_project(cli_test::six_inch);
    std::string fixed_ini = cli_test::six_inch;
    fixed_ini.replace(fixed_ini.find("source = moving"), 15, "source = fixed");
    cl::Project fixed = cl::parse_project(fixed_ini);
    CHECK(cl::worksheet(moving, 1).find("agree within 0.14 mm") != std::string::npos);
    CHECK(cl::worksheet(fixed, 1).find("agree within 0.28 mm") != std::string::npos);
}

TEST_CASE("the sheet's new sections stay out of the blank readings") {
    auto mirror = cli_test::scratch("sheetblank.ini", cli_test::six_inch);
    auto sheet = cli_test::run({"worksheet", mirror});
    CHECK(sheet.out.find("## Astigmatism") != std::string::npos);
    CHECK(sheet.out.find("## Star test") != std::string::npos);
    // a readings file is read back by reduce, so it holds the zones and nothing else
    auto blank = cli_test::run({"worksheet", mirror, "--csv"});
    CHECK(blank.out.find("Astigmatism") == std::string::npos);
    CHECK(blank.out.find("star") == std::string::npos);
    CHECK(blank.out.rfind("zone,night\n1,\n", 0) == 0);
}
