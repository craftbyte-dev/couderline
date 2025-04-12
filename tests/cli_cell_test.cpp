#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

using cli_test::run;

TEST_CASE("the six inch's cell") {
    auto mirror = cli_test::scratch("cell.ini", cli_test::six_inch);
    auto r = run({"cell", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with(
        "on a ring at its edge it would sag 14 nm at the centre, 1 nm of it beyond "
        "a refocus\na 6 inch mirror usually rests on 3 points\n"));
    CHECK(r.out.find("\n    1    0.0   53.3         53.3\n    2  -46.2  -26.7         53.3\n") !=
          std::string::npos);
    auto nine = run({"cell", mirror, "--points", "9"});
    CHECK(nine.out.find("\n    9 ") != std::string::npos);
    auto file = cli_test::scratch("cell.svg", "");
    CHECK(run({"cell", mirror, "--out", file}).out.ends_with("wrote " + file + "\n"));
    CHECK(run({"cell", mirror, "--points", "6"}).status == cl::cli::failed);
    CHECK(run({"cell", mirror, "--points", "3.5"}).status == cl::cli::usage);
}

TEST_CASE("cooling a mirror") {
    auto mirror = cli_test::scratch("cool.ini", cli_test::six_inch);
    auto still = run({"cool", mirror, "--warmer", "10C"});
    CHECK(still.status == cl::cli::ok);
    CHECK(still.out.starts_with("in still air: a time constant of "));
    auto fan = run({"cool", mirror, "--warmer", "18F", "--fan", "--within", "1K"});
    CHECK(fan.out.starts_with("with a fan: a time constant of "));
    CHECK(fan.out.find("within 1.0 of the air") != std::string::npos);
    // 18 F is 10 kelvin, so the focus moves as much as for 10C
    CHECK(fan.out.find("the focus moves 0.040 mm") != std::string::npos);
    CHECK(run({"cool", mirror}).status == cl::cli::usage);
    CHECK(run({"cool", mirror, "--warmer", "warm"}).status == cl::cli::usage);
    CHECK(run({"cool", mirror, "--warmer", "-2C"}).status == cl::cli::failed);
}
