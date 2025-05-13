#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

using cli_test::run;

TEST_CASE("converting units") {
    CHECK(run({"convert", "6", "in", "mm"}).out == "6 in is 152.4 mm\n");
    CHECK(run({"convert", "2", "lb", "kg"}).out == "2 lb is 0.907185 kg\n");
    CHECK(run({"convert", "68", "F", "C"}).out == "68 F is 20 C\n");
    CHECK(run({"convert", "1", "deg", "arcsec"}).out == "1 deg is 3600 arcsec\n");
    CHECK(run({"convert", "550", "nm", "um"}).out == "550 nm is 0.55 um\n");
    CHECK(run({"convert", "-40", "C", "F"}).out == "-40 C is -40 F\n");
}

TEST_CASE("units that do not go together") {
    auto r = run({"convert", "6", "in", "kg"});
    CHECK(r.status == cl::cli::usage);
    CHECK(r.err.starts_with("couderline convert: in and kg are not units of the same thing"));
    CHECK(run({"convert", "six", "in", "mm"}).status == cl::cli::usage);
    CHECK(run({"convert", "6", "in"}).status == cl::cli::usage);
}

TEST_CASE("the glasses") {
    auto r = run({"glasses"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with("glass      g/cm3  ppm/K  mm2/s  GPa  Poisson  J/gK\n"));
    CHECK(r.out.find("\npyrex       2.23   3.25   0.66   63     0.20  0.75\n") !=
          std::string::npos);
    CHECK(run({"glasses", "extra"}).status == cl::cli::usage);
}
