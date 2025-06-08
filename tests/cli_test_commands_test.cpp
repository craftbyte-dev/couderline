#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

using cli_test::run;

TEST_CASE("the zones of a six inch") {
    auto path = cli_test::scratch("zones.ini", cli_test::six_inch);
    auto r = run({"zones", path});
    CHECK(r.status == cl::cli::ok);
    CHECK(
        r.out.starts_with("5 zones of equal area, the source moving; millimetres\n"
                          "zone  inner  outer  middle  reading  tolerance\n"
                          "   1    0.0   34.1    17.0    0.000      0.768\n"));
    // the edge zone reads (72.2^2 - 17.0^2) / 4876.8 from the first, and may be 5.37 um times
    // 2438.4 / 72.2 off
    CHECK(r.out.ends_with("   5   68.2   76.2    72.2    1.009      0.181\n"));
}

TEST_CASE("zones changed on the command line") {
    auto r = run({"zones", "--diameter", "8in", "--focal-ratio", "6", "--zones", "7", "--hole",
                  "20mm", "--source", "fixed"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with("7 zones of equal area, the source fixed"));
    CHECK(r.out.find("\n   1   20.0   42.6    31.3    0.000") != std::string::npos);
    // a fixed source reads twice as far
    CHECK(r.out.ends_with("   7   94.4  101.6    98.0    3.535      0.200\n"));
}

TEST_CASE("zones asked for wrongly") {
    auto path = cli_test::scratch("zones2.ini", cli_test::six_inch);
    CHECK(run({"zones", path, "--zones", "4.5"}).status == cl::cli::usage);
    CHECK(run({"zones", path, "--zones", "1"}).status == cl::cli::usage);
    CHECK(run({"zones", path, "--source", "laser"}).status == cl::cli::usage);
    CHECK(run({"zones", path, "--wavelength", "50"}).status == cl::cli::usage);
}

TEST_CASE("zones read at their area") {
    auto mid = run({"zones", "--diameter", "6in", "--focal-ratio", "8", "--zones", "4"});
    auto area = run(
        {"zones", "--diameter", "6in", "--focal-ratio", "8", "--zones", "4", "--read-at", "area"});
    CHECK(area.status == cl::cli::ok);
    CHECK(area.out != mid.out);
    CHECK(run({"zones", "--diameter", "6in", "--focal-ratio", "8", "--read-at", "edge"}).status ==
          cl::cli::usage);
}

TEST_CASE("star testing the six inch") {
    auto mirror = cli_test::scratch("star.ini", cli_test::six_inch);
    auto r = run({"startest", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out ==
          "star test at 550 nm, 8 waves either side of focus\n"
          "rack the focuser 2.25 mm in and 2.25 mm out\n"
          "the disc is 0.28 mm across at the focus, with 8 rings\n"
          "an eyepiece of about 8 mm shows it best, 152x\n");
}

TEST_CASE("a star test shows a fast mirror's correction") {
    auto under =
        run({"startest", "--diameter", "10in", "--focal-ratio", "4", "--measured", "-0.6"});
    CHECK(under.status == cl::cli::findings);
    CHECK(under.out.find("a conic of -0.60 is under corrected by 1.41 waves: inside focus the "
                         "outer ring is bright") != std::string::npos);
    auto close = run({"startest", "--diameter", "10in", "--focal-ratio", "4", "--measured", "-0.98",
                      "--waves", "5"});
    CHECK(close.status == cl::cli::ok);
    CHECK(close.out.find("rack the focuser 0.35 mm in") != std::string::npos);
    CHECK(close.out.find("within a quarter wave: the two sides should look alike") !=
          std::string::npos);
    CHECK(run({"startest", "--diameter", "10in", "--focal-ratio", "4", "--waves", "60"}).status ==
          cl::cli::failed);
}

TEST_CASE("a star test as JSON") {
    auto r = run(
        {"startest", "--diameter", "10in", "--focal-ratio", "4", "--measured", "-0.6", "--json"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("\"rack\": 0.5632,\n  \"disc\": 0.1408,\n  \"rings\": 8,") !=
          std::string::npos);
    CHECK(r.out.find("\"signature\": \"under corrected by 1.41 waves") != std::string::npos);
}

TEST_CASE("astigmatism within a quarter wave, and past it") {
    auto mirror = cli_test::scratch("astig.ini", cli_test::six_inch);
    auto small = run({"astigmatism", mirror, "--difference", "0.1"});
    CHECK(small.status == cl::cli::ok);
    CHECK(small.out ==
          "0.10 mm between the diameters at the centre of curvature, a moving source\n"
          "astigmatism of 0.18 waves peak to valley, 0.036 rms, at 550 nm; a quarter "
          "wave is 0.14 mm\n"
          "within Rayleigh's quarter wave\n");
    auto large = run({"astigmatism", mirror, "--difference", "0.3"});
    CHECK(large.status == cl::cli::findings);
    CHECK(large.out.find("read it again with the mirror turned a quarter turn") !=
          std::string::npos);
}

TEST_CASE("turning the mirror says whose the astigmatism is") {
    auto mirror = cli_test::scratch("astig2.ini", cli_test::six_inch);
    auto own = run({"astigmatism", mirror, "--difference", "0.3", "--turned", "-0.25"});
    CHECK(own.out.find("the mirror's 0.28 mm, the stand's 0.02 mm\n"
                       "most of it is the mirror's own: work it out") != std::string::npos);
    auto stand = run({"astigmatism", mirror, "--difference", "0.3", "--turned", "0.2"});
    CHECK(stand.out.find("most of it is the stand's or the tester's") != std::string::npos);
    auto j = run({"astigmatism", mirror, "--difference", "0.3", "--turned", "0.2", "--json"});
    CHECK(j.out.find("\"mirror\": 0.05,\n  \"stand\": 0.25\n") != std::string::npos);
    CHECK(run({"astigmatism", mirror}).status == cl::cli::usage);
}
