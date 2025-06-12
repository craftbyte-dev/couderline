#include <cmath>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"
#include "couderline/balance.hpp"
#include "couderline/error.hpp"
#include "couderline/project.hpp"

using cli_test::run;

namespace {

std::string weighed() {
    return std::string(cli_test::six_inch) +
           "[balance]\ncell = 0.8 kg\ntube = 2.5 kg\nfocuser = 400 g\nfinder = 0.3 kg\n"
           "eyepiece = 0.2 kg\nshroud ring = 0.25 kg at 1150 mm\nheavier eyepiece = 0.5 kg\n";
}

}  // namespace

TEST_CASE("the parts placed by the tube's layout") {
    cl::Project p = cl::parse_project(weighed());
    REQUIRE(p.parts.size() == 6);
    CHECK(std::isnan(p.parts.front().at));
    CHECK(p.parts.back().name == "shroud ring");
    CHECK(p.parts.back().at == 1150);
    CHECK(p.heavier == 0.5);
    auto placed = cl::placed_parts(p);
    CHECK(placed.front().name == "mirror");
    for (const auto& part : placed) {
        CHECK_FALSE(std::isnan(part.at));
    }
}

TEST_CASE("the balance command") {
    auto r = run({"balance", cli_test::scratch("bal.ini", weighed())});
    // a light six inch cannot hold a half kilogram more on friction alone, as small Dobsonians
    // are known to slip: 0.5 kg 546 mm up a 5.46 kg tube wants bearings of 500 mm
    CHECK(r.status == cl::cli::findings);
    CHECK(
        r.out.starts_with("part           kg  from the bottom, mm\n"
                          "mirror       1.01                   37\n"));
    CHECK(r.out.find("5.46 kg in all, balancing 544 mm up from the bottom") != std::string::npos);
    CHECK(r.out.find("an eyepiece 0.50 kg heavier moves it 46 mm; bearings of 500 mm radius") !=
          std::string::npos);
    CHECK(r.out.ends_with("sliding counterweight, or fit a friction brake\n"));
    // a lighter swap is held by bearings that fit
    std::string light = weighed();
    light.replace(light.find("heavier eyepiece = 0.5 kg"), 25, "heavier eyepiece = 0.1 kg");
    auto held = run({"balance", cli_test::scratch("bal4.ini", light)});
    CHECK(held.status == cl::cli::ok);
    auto more = run({"balance", cli_test::scratch("bal2.ini", weighed()), "--heavier", "1 kg"});
    CHECK(more.out.find("an eyepiece 1.00 kg heavier") != std::string::npos);
}

TEST_CASE("a balance written wrongly") {
    auto plain = cli_test::scratch("bal3.ini", cli_test::six_inch);
    CHECK(run({"balance", plain}).status == cl::cli::usage);
    std::string base = std::string(cli_test::six_inch) + "[balance]\n";
    CHECK_THROWS_AS(cl::parse_project(base + "tube = heavy\n"), cl::InputError);
    CHECK_THROWS_AS(cl::parse_project(base + "camera = 1 kg\n"), cl::InputError);
    CHECK_THROWS_AS(cl::parse_project(base + "friction = 2\n"), cl::InputError);
    CHECK_THROWS_AS(cl::parse_project(base + "tube = 2 kg at far\n"), cl::InputError);
    try {
        cl::parse_project(base + "camera = 1 kg\n");
    } catch (const cl::InputError& e) {
        CHECK(std::string(e.what()).find("camera: say where it is, as 1 kg at 900 mm") !=
              std::string::npos);
    }
}

TEST_CASE("the rocker matches the two motions") {
    auto mirror = cli_test::scratch("rocker.ini", weighed());
    auto r = run({"rocker", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("in a 3.3 kg rocker box\n") != std::string::npos);
    CHECK(r.out.find("altitude  push up, N  push round, N\n") != std::string::npos);
    CHECK(r.out.find("make the two pushes alike at 45 degrees\n") != std::string::npos);
}

TEST_CASE("the rocker on pads and bearings given") {
    auto mirror = cli_test::scratch("rocker2.ini", weighed());
    auto r = run({"rocker", mirror, "--pads", "150mm", "--bearing", "100mm", "--rocker", "3kg"});
    CHECK(r.out.find("on 100 mm bearings") != std::string::npos);
    CHECK(r.out.find("with the azimuth pads at 150 mm\n") != std::string::npos);
    // a box far too heavy for its pads wants them in closer than they can stand
    auto heavy = run({"rocker", mirror, "--rocker", "60kg"});
    CHECK(heavy.status == cl::cli::findings);
    CHECK(heavy.out.find("too close in to stand on") != std::string::npos);
    CHECK(run({"rocker", cli_test::scratch("rocker3.ini", cli_test::six_inch)}).status ==
          cl::cli::usage);
}
