#include "couderline/drawing.hpp"

#include <string>

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"
#include "couderline/error.hpp"

TEST_CASE("a six inch from the side") {
    cl::Mirror m{152.4, 1219.2};
    cl::TubeParts parts;
    cl::Tube t = cl::layout(m, parts);
    std::string s = cl::side_view_svg(m, t, parts);
    // as long as the tube with 20 mm round it
    CHECK(s.starts_with("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1332.4mm\""));
    CHECK(s.find("<rect x=\"20.0\"") != std::string::npos);
    CHECK(s.find("stroke=\"#36c\"") != std::string::npos);
    CHECK(s.find(">1292 mm long, 208 mm wide</text>") != std::string::npos);
    CHECK(s.ends_with("</svg>\n"));
}

TEST_CASE("a tube that cannot be drawn") {
    cl::Mirror m{152.4, 1219.2};
    cl::TubeParts parts;
    cl::Tube t = cl::layout(m, parts);
    t.inside = 100;
    CHECK_THROWS_AS(cl::side_view_svg(m, t, parts), cl::DesignError);
}

TEST_CASE("the tube command draws it") {
    auto mirror = cli_test::scratch("side.ini", cli_test::six_inch);
    auto file = cli_test::scratch("side.svg", "");
    auto r = cli_test::run({"tube", mirror, "--out", file});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.ends_with("wrote " + file + ": the tube from the side, to scale\n"));
}
