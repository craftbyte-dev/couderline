#include "couderline/report.hpp"

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

TEST_CASE("the six inch's report") {
    cl::Project p = cl::parse_project(cli_test::six_inch);
    std::string r = cl::report(p);
    CHECK(r.starts_with(
        "# Garden six\n\n## The mirror\n\n152.4 mm at f/8.00: a focal length of 1219.2 "
        "mm, a radius of curvature of 2438.4 mm, a conic of -1.00.\n"));
    CHECK(r.find("| #80 | 1.191 | 48 |\n") != std::string::npos);
    CHECK(r.find("the conic must be held between -1.95 and -0.05") != std::string::npos);
    CHECK(r.find("| 5 | 72.2 | 1.009 | 0.181 |\n") != std::string::npos);
    CHECK(r.find("A 38 mm diagonal lights") != std::string::npos);
    CHECK(r.find("\n\nA 6 inch mirror usually rests on 3 points.") != std::string::npos);
    CHECK(r.find("| 55 mm | 22 | 6.9 mm |\n") != std::string::npos);
    CHECK(r.find("collimate to 3.66 mm") != std::string::npos);
    CHECK(r.find("## Polishing\n\nCast a lap of 22 mm facets with 3.5 mm channels, set 6.4 mm off "
                 "the centre: 19 facets whole and 11 cut at the edge, about 84 g of pitch") !=
          std::string::npos);
    CHECK(r.find("Figured from the best sphere, of radius 2439.0 mm, it takes off 73 nm at most") !=
          std::string::npos);
    CHECK(r.find("Star test it 2.25 mm either side of focus with an eyepiece of about 8 mm.\n") !=
          std::string::npos);
    CHECK(r.find("The diagonal keeps ") != std::string::npos);
}

TEST_CASE("a slow small mirror's report says to stop at a sphere") {
    cl::Project p = cl::parse_project("[mirror]\ndiameter = 4 in\nfocal = 40 in\n");
    std::string r = cl::report(p);
    CHECK(r.starts_with("# A telescope mirror\n"));
    CHECK(r.find("polish it spherical and stop") != std::string::npos);
    // a sphere has no best sphere to figure from, and no diagonal was given to cost contrast
    CHECK(r.find("Figured from the best sphere") == std::string::npos);
}

TEST_CASE("the design command") {
    auto mirror = cli_test::scratch("design.ini", cli_test::six_inch);
    auto r = cli_test::run({"design", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with("# Garden six\n"));
    auto file = cli_test::scratch("design.md", "");
    CHECK(cli_test::run({"design", mirror, "--out", file}).out ==
          "wrote " + file + ": the design of Garden six\n");
}

TEST_CASE("a fast ten inch's report") {
    cl::Project p = cl::read_project(COUDERLINE_EXAMPLES "/ten-inch-f4.ini");
    std::string r = cl::report(p);
    CHECK(r.find("Cast a lap of 36 mm facets with 6.0 mm channels") != std::string::npos);
    // a fast mirror's diameters must agree far more closely than a slow one's
    CHECK(r.find("null within 0.04 mm of each other") != std::string::npos);
    CHECK(r.find("Star test it 0.56 mm either side of focus with an eyepiece of about 4 mm.") !=
          std::string::npos);
    CHECK(r.find("## The tube\n\n") != std::string::npos);
}

TEST_CASE("a Cassegrain primary's report leaves the Newtonian's parts out") {
    cl::Project p = cl::read_project(COUDERLINE_EXAMPLES "/dall-kirkham-primary.ini");
    std::string r = cl::report(p);
    CHECK(r.find("## The secondary\n\nA Cassegrain primary") != std::string::npos);
    CHECK(r.find("## The tube") == std::string::npos);
    // nothing in the light path is given, so no contrast is costed
    CHECK(r.find("The diagonal keeps") == std::string::npos);
    // tested with a fixed source, whose nulls move twice as far
    CHECK(
        r.find("source fixed. Turn the mirror on its stand: the two diameters must null within") !=
        std::string::npos);
}

TEST_CASE("the six inch's astigmatism") {
    cl::Project p = cl::parse_project(cli_test::six_inch);
    CHECK(cl::report(p).find("must null within 0.14 mm of each other") != std::string::npos);
}
