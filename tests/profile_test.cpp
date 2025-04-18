#include "couderline/profile.hpp"

#include <string>

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"
#include "couderline/error.hpp"

namespace fc = cl::foucault;

TEST_CASE("the zones standing high") {
    cl::Mirror m{152.4, 1219.2};
    auto z = fc::screen(m, 6);
    cl::Mirror sphere = m;
    sphere.conic = 0;
    auto r = fc::reduce(m, z, fc::readings(sphere, z));
    // a sphere where a paraboloid is wanted stands high at the centre and the edge
    auto high = fc::high_zones(r, 0);
    REQUIRE_FALSE(high.empty());
    CHECK(high.front() == 1);
    CHECK(high.back() == 6);
    CHECK(fc::high_zones(fc::reduce(m, z, fc::readings(m, z)), 1e-9).empty());
    CHECK_THROWS_AS(fc::high_zones(r, -1), cl::DesignError);
}

TEST_CASE("the profile as a chart") {
    cl::Mirror m{152.4, 1219.2};
    auto z = fc::screen(m, 6);
    auto r = fc::reduce(m, z, fc::readings(m, z));
    std::string s = fc::profile_svg(r, m.radius());
    CHECK(s.starts_with("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 480 240\""));
    CHECK(s.find("<polyline") != std::string::npos);
    CHECK(s.find(">+69 nm</text>") != std::string::npos);
    CHECK(s.find("edge, 76 mm") != std::string::npos);
    CHECK_THROWS_AS(fc::profile_svg(r, 0), cl::DesignError);
    CHECK_THROWS_AS(fc::profile_svg(r, 76, 50, 50), cl::DesignError);
}

TEST_CASE("the profile command") {
    auto mirror = cli_test::scratch("profile.ini", cli_test::six_inch);
    auto sheet = cli_test::scratch("profile.csv",
                                   "zone,sphere,done\n1,0,0\n2,0,0.287\n3,0,0.530\n"
                                   "4,0,0.770\n5,0,1.009\n");
    // a six inch f/8 left a sphere strays only 25 nm either way, under a sixteenth of a wave; at
    // f/5 it strays four times as far
    auto gentle = cli_test::run({"profile", mirror, sheet, "--session", "sphere"});
    CHECK(gentle.status == cl::cli::ok);
    std::string five = cli_test::six_inch;
    five.replace(five.find("focal ratio = 8"), 15, "focal ratio = 5");
    auto fast = cli_test::scratch("profile5.ini", five);
    auto sphere = cli_test::run({"profile", fast, sheet, "--session", "sphere"});
    CHECK(sphere.status == cl::cli::findings);
    CHECK(sphere.out.starts_with("sphere: the surface above the figure wanted"));
    CHECK(sphere.out.find("high: work it") != std::string::npos);
    auto file = cli_test::scratch("profile.svg", "");
    auto done = cli_test::run({"profile", mirror, sheet, "--out", file});
    CHECK(done.status == cl::cli::ok);
    CHECK(done.out.find("no zone stands high by a sixteenth of a wave\n") != std::string::npos);
    CHECK(done.out.ends_with("wrote " + file + "\n"));
    CHECK(cli_test::run({"profile", mirror, sheet, "--session", "x"}).status == cl::cli::usage);
}
