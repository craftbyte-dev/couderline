#include <fstream>

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

using cli_test::run;

TEST_CASE("grinding a six inch from a flat blank") {
    auto mirror = cli_test::scratch("grind.ini", cli_test::six_inch);
    auto r = run({"grind", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with("1.191 mm of a 1.191 mm sagitta to go;"));
    CHECK(r.out.find("grit  microns  takes off  wets  grit, g  done when\n") != std::string::npos);
    CHECK(r.out.find("\n#80       180      1.191    48      145  the sagitta reads") !=
          std::string::npos);
    CHECK(r.out.find("\n#3um        3      0.015     5       15  under a loupe") !=
          std::string::npos);
    CHECK(r.out.find(" wets in all, about 13.3 hours at the stand\n") != std::string::npos);
    // a cap of 1.191 mm on a six inch is 10.9 cm3 of pyrex, and the finer grits a layer each
    CHECK(
        r.out.ends_with("the curve takes out 24 g of glass and the finer grits 54 g more; have "
                        "495 g of grit in all\n"));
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

TEST_CASE("a spherometer reading as a curve") {
    auto r = run({"spherometer", "--span", "50mm", "--reading", "0.5127mm"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out ==
          "a radius of curvature of 2438.3 mm, a focal length of 1219.2 mm\n"
          "read to 0.010 mm, the radius is good to 47.5 mm either way\n");
    auto tool = run({"spherometer", "--span", "50mm", "--ball", "3mm", "--reading", "0.5127mm",
                     "--convex", "--resolution", "0.002mm"});
    CHECK(tool.out.starts_with("a radius of curvature of 2435.3 mm"));
    CHECK(tool.out.find("good to 9.5 mm") != std::string::npos);
}

TEST_CASE("the reading to grind to") {
    auto r = run({"spherometer", "--span", "50mm", "--focal", "48in"});
    CHECK(r.out ==
          "a radius of 2438.4 mm reads 0.513 mm on this spherometer when the curve is done\n");
    CHECK(run({"spherometer", "--span", "50mm", "--radius", "2438.4mm"}).out == r.out);
}

TEST_CASE("a spherometer asked wrongly") {
    CHECK(run({"spherometer", "--reading", "0.5mm"}).status == cl::cli::usage);
    CHECK(run({"spherometer", "--span", "50mm"}).status == cl::cli::usage);
    CHECK(
        run({"spherometer", "--span", "50mm", "--reading", "0.5mm", "--radius", "2000mm"}).status ==
        cl::cli::usage);
    CHECK(run({"spherometer", "--span", "50mm", "--radius", "2000mm", "--convex"}).status ==
          cl::cli::usage);
    CHECK(run({"spherometer", "--span", "50mm", "--radius", "40mm"}).status == cl::cli::failed);
    CHECK(run({"spherometer", "--span", "50mm", "--reading", "0.5mm", "x"}).status ==
          cl::cli::usage);
}

TEST_CASE("measuring the curve with a tape") {
    auto r = run({"measure", "--tape", "2441"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out == "radius of curvature 2441.0 mm give or take 1.0 mm, focal length 1220.5 mm\n");
}

TEST_CASE("a measured curve against the design") {
    auto mirror = cli_test::scratch("measure.ini", cli_test::six_inch);
    auto shallow = run({"measure", mirror, "--tape", "2470"});
    CHECK(shallow.status == cl::cli::findings);
    CHECK(shallow.out.find("f/8.10 against the f/8.00 designed, 31.6 mm long\n"
                           "grind 0.015 mm deeper at the centre to reach the design\n") !=
          std::string::npos);
    auto deep = run({"measure", mirror, "--tape", "2330"});
    CHECK(deep.status == cl::cli::findings);
    CHECK(deep.out.find("the curve is 0.055 mm deeper than designed") != std::string::npos);
    auto close = run({"measure", mirror, "--tape", "2455"});
    CHECK(close.status == cl::cli::ok);
    CHECK(close.out.find("within one percent of the design: make the tube to suit") !=
          std::string::npos);
}

TEST_CASE("a source and its image, and the sun") {
    auto mirror = cli_test::scratch("measure2.ini", cli_test::six_inch);
    auto pair = run({"measure", mirror, "--source", "9000", "--image", "1410"});
    CHECK(pair.status == cl::cli::ok);
    CHECK(pair.out.find("radius of curvature 2438.0 mm give or take 1.5 mm") != std::string::npos);
    CHECK(pair.out.find("inside what the measurement can tell") != std::string::npos);
    auto sun = run({"measure", "--sun", "11.35", "--to", "0.05"});
    CHECK(sun.out ==
          "radius of curvature 2439.5 mm give or take 42.1 mm, focal length 1219.8 mm\n");
}

TEST_CASE("measure wants one way of measuring") {
    CHECK(run({"measure"}).status == cl::cli::usage);
    CHECK(run({"measure", "--tape", "2400", "--sun", "11"}).status == cl::cli::usage);
    CHECK(run({"measure", "--source", "9000"}).status == cl::cli::usage);
    CHECK(run({"measure", "--tape", "0"}).status == cl::cli::failed);
}

TEST_CASE("a pitch lap for the six inch") {
    auto mirror = cli_test::scratch("lap.ini", cli_test::six_inch);
    auto svg = cli_test::scratch("lap.svg", "");
    auto r = run({"lap", mirror, "--room", "20C", "--out", svg});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out ==
          "a 152.4 mm lap of 22.0 mm facets with 3.5 mm channels, set off 6.4 mm\n"
          "19 facets whole and 11 cut at the edge, 71% of the lap\n"
          "84 g of pitch at 6.0 mm thick; melt half as much again for the pour\n"
          "for a room at 20 C, Gugolz 64 or a pitch as hard\n"
          "the lap drawn in " +
              svg + "\n");
    std::ifstream drawn(svg);
    std::string first;
    std::getline(drawn, first);
    CHECK(first.rfind("<svg ", 0) == 0);
}

TEST_CASE("a lap that cannot be cut") {
    CHECK(run({"lap", "--diameter", "6in", "--focal-ratio", "8", "--facet", "20mm", "--channel",
               "25mm"})
              .status == cl::cli::failed);
    CHECK(run({"lap", "--diameter", "6in", "--focal-ratio", "8", "--room", "70C"}).status ==
          cl::cli::failed);
}

TEST_CASE("a measurement and a lap as JSON") {
    auto mirror = cli_test::scratch("measurej.ini", cli_test::six_inch);
    auto m = run({"measure", mirror, "--tape", "2470", "--json"});
    CHECK(m.status == cl::cli::ok);
    CHECK(m.out.find("\"curvature\": 2470.0,\n  \"uncertainty\": 1.0,\n  \"focal\": 1235.0,\n"
                     "  \"designed\": 2438.4,\n  \"off\": 31.6,") != std::string::npos);
    auto l = run({"lap", mirror, "--room", "15C", "--json"});
    CHECK(l.out.find("\"whole\": 19,\n  \"cut\": 11,") != std::string::npos);
    CHECK(l.out.find("\"gugolz\": 55,\n  \"facets\": [\n    {\n      \"x\": ") !=
          std::string::npos);
}

TEST_CASE("the grinding schedule as JSON") {
    auto mirror = cli_test::scratch("grindj.ini", cli_test::six_inch);
    auto r = run({"grind", mirror, "--json"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("\"kind\": \"grind\",\n  \"sagitta\": 1.190915822,") != std::string::npos);
    CHECK(r.out.find("\"wets\": 160,\n  \"stages\": [\n    {\n      \"grit\": \"80\",\n"
                     "      \"microns\": 180.0,") != std::string::npos);
    CHECK(r.out.find("\"gritGrams\": 145.0,") != std::string::npos);
}
