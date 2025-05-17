#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

using cli_test::run;

TEST_CASE("a six inch's tolerances") {
    auto mirror = cli_test::scratch("tol.ini", cli_test::six_inch);
    auto r = run({"tolerance", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(
        r.out.starts_with("at 550 nm a sphere is 0.264 wave from the paraboloid at best focus\n"
                          "Rayleigh's quarter wave allows a conic from -1.95 to -0.05\n"
                          "a sphere will not do: it must be parabolised\n"));
    CHECK(r.out.ends_with("   5    72.2      0.181\n"));
    // in red light a sphere is nearer a quarter wave
    auto red = run({"tolerance", mirror, "--wavelength", "650nm"});
    CHECK(red.out.starts_with("at 650 nm a sphere is 0.224 wave"));
    CHECK(red.out.find("a sphere will do") != std::string::npos);
}

TEST_CASE("a ronchigram to compare with the glass") {
    auto mirror = cli_test::scratch("ronchi.ini", cli_test::six_inch);
    auto r = run({"ronchi", mirror, "--offset", "-6mm", "--pixels", "40"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with("<svg xmlns"));
    auto file = cli_test::scratch("ronchi.svg", "");
    auto w = run({"ronchi", mirror, "--offset", "8mm", "--lpi", "133", "--out", file});
    CHECK(w.out ==
          "a 133 line grating 8.0 mm outside the centre of curvature: about 5.2 bands "
          "across a sphere\nwrote " +
              file + "\n");
    CHECK(run({"ronchi", mirror}).status == cl::cli::usage);
    CHECK(run({"ronchi", mirror, "--offset", "6mm", "--pixels", "40.5"}).status == cl::cli::usage);
    CHECK(run({"ronchi", mirror, "--offset", "6mm", "--lpi", "0"}).status == cl::cli::failed);
}

TEST_CASE("tolerances and worksheets take the screen and tester options") {
    auto mirror = cli_test::scratch("tol3.ini", cli_test::six_inch);
    auto seven = run({"tolerance", mirror, "--zones", "7", "--source", "fixed"});
    CHECK(seven.status == cl::cli::ok);
    CHECK(seven.out.find("\n   7 ") != std::string::npos);
    auto sheet = run({"worksheet", mirror, "--zones", "4", "--csv", "--readings", "1"});
    CHECK(sheet.out == "zone,night\n1,\n2,\n3,\n4,\n");
    CHECK(run({"tolerance", mirror, "--zones", "2.5"}).status == cl::cli::usage);
}

TEST_CASE("the ronchi command's strip") {
    auto mirror = cli_test::scratch("strip.ini", cli_test::six_inch);
    auto r = run({"ronchi", mirror, "--strip"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find(">-6.0 mm</text>") != std::string::npos);
    auto file = cli_test::scratch("strip.svg", "");
    auto w = run({"ronchi", mirror, "--strip", "--offset", "8mm", "--out", file});
    CHECK(w.out == "wrote " + file + ": four ronchigrams from -8.0 to 8.0 mm\n");
}
