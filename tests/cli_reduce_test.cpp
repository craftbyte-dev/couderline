#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"
#include "couderline/project.hpp"

using cli_test::run;

namespace {

/// Three nights on the six inch: a sphere, half way, and finished, the zone middles of a five
/// zone screen read with a moving source.
const char* nights =
    "zone,sphere,half way,done\n"
    "1,0,0,0\n"
    "2,0,0.143,0.287\n"
    "3,0,0.265,0.530\n"
    "4,0,0.385,0.770\n"
    "5,0,0.504,1.009\n"
    "5,,,1.010\n";

}  // namespace

TEST_CASE("the last night, a finished mirror") {
    auto mirror = cli_test::scratch("reduce.ini", cli_test::six_inch);
    auto sheet = cli_test::scratch("reduce.csv", nights);
    auto r = run({"reduce", mirror, sheet});
    INFO(r.out);
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with("done\nzone  middle  measured  ideal  error  tolerance  spread\n"));
    CHECK(r.out.find("conic -1.00;") != std::string::npos);
    CHECK(r.out.find("Rayleigh's quarter wave met, Marechal's fourteenth met\n") !=
          std::string::npos);
    CHECK(r.out.ends_with("within every tolerance: it is finished, and ready to be coated\n"));
}

TEST_CASE("a night still to figure") {
    auto mirror = cli_test::scratch("reduce2.ini", cli_test::six_inch);
    auto sheet = cli_test::scratch("reduce2.csv", nights);
    auto r = run({"reduce", mirror, sheet, "--session", "sphere"});
    CHECK(r.status == cl::cli::findings);
    CHECK(r.out.starts_with("sphere\n"));
    CHECK(r.out.find("conic 0.00;") != std::string::npos);
    CHECK(r.out.find("undercorrected, a conic of 0.00 where -1.00 is wanted: deepen the centre") !=
          std::string::npos);
}

TEST_CASE("every night at once") {
    auto mirror = cli_test::scratch("reduce3.ini", cli_test::six_inch);
    auto sheet = cli_test::scratch("reduce3.csv", nights);
    auto r = run({"reduce", mirror, sheet, "--all"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with("session   conic"));
    CHECK(r.out.find("\nsphere     0.00") != std::string::npos);
    CHECK(r.out.find("\nhalf way  -0.50") != std::string::npos);
    CHECK(r.out.find("\ndone      -1.00          0.00  under 1/100  under 1/100    1.00\n") !=
          std::string::npos);
    CHECK(r.out.find("\nhalf way  -0.50          0.00  1/11.2       1/26.8         0.95\n") !=
          std::string::npos);
}

TEST_CASE("readings that cannot be reduced") {
    auto mirror = cli_test::scratch("reduce4.ini", cli_test::six_inch);
    auto sheet = cli_test::scratch("reduce4.csv", nights);
    CHECK(run({"reduce", mirror}).status == cl::cli::usage);
    CHECK(run({"reduce", mirror, sheet, "--session", "monday"}).status == cl::cli::usage);
    CHECK(run({"reduce", mirror, sheet, "--session", "done", "--all"}).status == cl::cli::usage);
    auto short_ = cli_test::scratch("reduce5.csv", "zone,a\n1,0\n2,0.1\n");
    auto r = run({"reduce", mirror, short_});
    CHECK(r.status == cl::cli::failed);
    CHECK(r.err.find(short_ + ", line 1: a has no reading of zone 3") != std::string::npos);
}

TEST_CASE("a reduction as JSON") {
    auto mirror = cli_test::scratch("reduce6.ini", cli_test::six_inch);
    auto sheet = cli_test::scratch("reduce6.csv", nights);
    auto r = run({"reduce", mirror, sheet, "--session", "half way", "--json"});
    CHECK(r.status == cl::cli::findings);
    CHECK(r.out.starts_with("{\n  \"generator\": \"couderline "));
    CHECK(r.out.find("\"kind\": \"reduction\",\n  \"session\": \"half way\",\n  \"conic\": -0.5") !=
          std::string::npos);
    CHECK(r.out.find("\"zonesOut\": [\n    5\n  ]") != std::string::npos);
    CHECK(r.out.find("\"advice\": \"undercorrected") != std::string::npos);
}

TEST_CASE("a night whose readings wander") {
    auto mirror = cli_test::scratch("reduce7.ini", cli_test::six_inch);
    auto sheet =
        cli_test::scratch("reduce7.csv", "zone,rough\n1,0\n2,0.55\n3,0.25\n4,1.20\n5,0.70\n");
    auto r = run({"reduce", mirror, sheet});
    CHECK(r.out.find("conic -0.83 give or take 0.47;") != std::string::npos);
    // no advice to deepen the centre on readings like these
    CHECK(
        r.out.ends_with("the readings scatter too much to judge the conic by: read each zone "
                        "three times or more\n"));
}

TEST_CASE("a night read with the other source") {
    std::string fixed = cli_test::six_inch;
    auto mirror = cli_test::scratch("reduce8.ini", fixed);
    // the done night's readings doubled, as a fixed source would give them
    auto sheet =
        cli_test::scratch("reduce8.csv", "zone,fixed\n1,0\n2,0.574\n3,1.060\n4,1.540\n5,2.018\n");
    auto r = run({"reduce", mirror, sheet});
    CHECK(r.out.find("conic -2.00") != std::string::npos);
    CHECK(r.out.ends_with("were these readings taken with a fixed source?\n"));
}

TEST_CASE("a zone whose readings wander") {
    auto mirror = cli_test::scratch("reduce9.ini", cli_test::six_inch);
    // zone 5 read three times across 0.2 mm, where its tolerance is 0.181
    auto sheet = cli_test::scratch(
        "reduce9.csv", "zone,night\n1,0\n2,0.287\n3,0.530\n4,0.770\n5,0.90\n5,1.10\n5,1.01\n");
    auto r = run({"reduce", mirror, sheet});
    CHECK(
        r.out.ends_with("zone 5's readings scatter by 0.100 mm, a third of its tolerance or more: "
                        "read it again\n"));
    CHECK(r.out.find("zone 1's") == std::string::npos);
}

TEST_CASE("the profile command's CSV") {
    std::string ex = COUDERLINE_EXAMPLES;
    auto r =
        run({"profile", ex + "/garden-six/mirror.ini", ex + "/garden-six/readings.csv", "--csv"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.rfind("zone,middle_mm,measured_mm,wanted_mm,surface_nm,wavefront_waves,high\n"
                      "1,15.55,0.0000,0.0000,0.2,0.0006,no\n",
                      0) == 0);
    CHECK(r.out.ends_with("6,72.88,1.0330,1.0395,0.3,0.0009,no\n"));
    // the chart is still drawn when asked for, and stays out of the CSV
    auto svg = cli_test::scratch("profilecsv.svg", "");
    auto both = run({"profile", ex + "/garden-six/mirror.ini", ex + "/garden-six/readings.csv",
                     "--csv", "--out", svg});
    CHECK(both.out == r.out);
    CHECK(cl::read_file(svg).rfind("<svg ", 0) == 0);
}
