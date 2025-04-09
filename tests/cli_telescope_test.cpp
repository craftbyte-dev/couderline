#include <string>

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

using cli_test::run;

TEST_CASE("a tube for the six inch") {
    auto mirror = cli_test::scratch("tube.ini", cli_test::six_inch);
    auto r = run({"tube", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(
        r.out.starts_with("part                     millimetres\n"
                          "tube inside                    202.4\n"));
    CHECK(r.out.find("diagonal to focus              179.2\n") != std::string::npos);
    CHECK(r.out.find("diagonal 38.0 mm minor axis, 53.7 mm major") != std::string::npos);
    CHECK(r.out.find("blocks 25% of the diameter, 6.2% of the light") != std::string::npos);
}

TEST_CASE("a tube with the diagonal the file names") {
    std::string text = std::string(cli_test::six_inch) + "[tube]\ndiagonal = 44 mm\n";
    auto r = run({"tube", cli_test::scratch("tube2.ini", text)});
    CHECK(r.out.find("diagonal 44.0 mm minor axis") != std::string::npos);
    std::string small = std::string(cli_test::six_inch) + "[tube]\ndiagonal = 15 mm\n";
    auto s = run({"tube", cli_test::scratch("tube3.ini", small)});
    CHECK(s.status == cl::cli::failed);
    CHECK(s.err.find("a 15.0 mm diagonal is smaller than the 22.4 mm cone it must catch") !=
          std::string::npos);
}

TEST_CASE("a diagonal for a throw") {
    auto r = run({"diagonal", "--diameter", "6in", "--focal-ratio", "8", "--throw", "150mm",
                  "--field", "12mm"});
    CHECK(r.status == cl::cli::ok);
    CHECK(
        r.out.starts_with("29.3 mm lights the field asked for; the stock size:\n"
                          "diagonal 32.0 mm minor axis"));
    CHECK(run({"diagonal", "--diameter", "6in", "--focal-ratio", "8"}).status == cl::cli::usage);
    CHECK(run({"diagonal", "--diameter", "6in", "--focal-ratio", "8", "--throw", "900mm"}).status ==
          cl::cli::failed);
}
