#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

using cli_test::run;

TEST_CASE("grinding a six inch from a flat blank") {
    auto mirror = cli_test::scratch("grind.ini", cli_test::six_inch);
    auto r = run({"grind", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with("1.191 mm of a 1.191 mm sagitta to go;"));
    CHECK(r.out.find("\n#80       180      1.191    48  the sagitta reads") != std::string::npos);
    CHECK(r.out.find("\n#3um        3      0.015     5  under a loupe") != std::string::npos);
    CHECK(r.out.ends_with(" wets in all, about 13.3 hours at the stand\n"));
}

TEST_CASE("grinding from a spherometer reading") {
    auto mirror = cli_test::scratch("grind2.ini", cli_test::six_inch);
    // a 50 mm span sunk 0.35 mm: a radius of 3572 mm, so 0.81 mm of the 1.19 is cut and the
    // rest is #120's to finish
    auto r = run({"grind", mirror, "--reading", "0.35mm", "--span", "50mm"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with(
        "the spherometer reads a radius of 3571.6 mm, a focal length of 1785.8 mm: "
        "0.813 mm cut\n0.378 mm of a 1.191 mm sagitta to go"));
    CHECK(r.out.find("\n#120      115      0.378") != std::string::npos);
    // sunk twice as deep is a curve too short
    auto deep = run({"grind", mirror, "--reading", "0.70mm", "--span", "50mm"});
    CHECK(deep.status == cl::cli::findings);
    CHECK(deep.out.find("1.626 mm deep, past the 1.191 mm wanted") != std::string::npos);
}

TEST_CASE("ground too deep") {
    auto mirror = cli_test::scratch("grind3.ini", cli_test::six_inch);
    auto r = run({"grind", mirror, "--cut", "1.5mm"});
    CHECK(r.status == cl::cli::findings);
    CHECK(r.out.find("the focal length is short; grind with the tool on top") != std::string::npos);
}

TEST_CASE("grinding asked wrongly") {
    auto mirror = cli_test::scratch("grind4.ini", cli_test::six_inch);
    CHECK(run({"grind", mirror, "--cut", "0.5mm", "--reading", "0.5mm"}).status == cl::cli::usage);
    CHECK(run({"grind", mirror, "--reading", "0.5mm"}).status == cl::cli::usage);
    CHECK(run({"grind", mirror, "--cut", "-1mm"}).status == cl::cli::failed);
}
