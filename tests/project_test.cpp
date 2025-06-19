#include "couderline/project.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;

namespace {

const char* six =
    "[mirror]\n"
    "name = Garden six\n"
    "diameter = 6 in\n"
    "focal ratio = 8\n"
    "thickness = 1 in\n"
    "glass = Pyrex\n"
    "\n"
    "[screen]\n"
    "zones = 5\n"
    "hole = 15 mm\n"
    "\n"
    "[tester]\n"
    "source = fixed\n"
    "wavelength = 0.55 um\n"
    "\n"
    "[tube]\n"
    "focuser = 2.5 in\n"
    "diagonal = 32 mm\n";

std::string message(const std::string& text) {
    try {
        cl::parse_project(text);
    } catch (const cl::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("a whole mirror file") {
    cl::Project p = cl::parse_project(six);
    CHECK(p.name == "Garden six");
    CHECK_THAT(p.mirror.diameter, WithinAbs(152.4, 1e-9));
    CHECK_THAT(p.mirror.focal, WithinAbs(1219.2, 1e-9));
    CHECK(p.mirror.glass == "pyrex");
    CHECK(p.zones.size() == 5);
    CHECK_THAT(p.zones.front().inner, WithinAbs(15, 1e-12));
    CHECK(p.source == cl::foucault::Source::fixed);
    CHECK_THAT(p.wavelength, WithinAbs(550, 1e-9));
    CHECK_THAT(p.tube.focuser, WithinAbs(63.5, 1e-9));
    CHECK_THAT(*p.diagonal, WithinAbs(32, 1e-12));
}

TEST_CASE("only the mirror is needed") {
    cl::Project p = cl::parse_project("[mirror]\ndiameter = 200\nfocal = 1200\n");
    CHECK(p.zones.size() == 6);
    CHECK(p.source == cl::foucault::Source::moving);
    CHECK_FALSE(p.diagonal.has_value());
    CHECK_THAT(p.mirror.conic, WithinAbs(-1, 1e-12));
}

TEST_CASE("a screen by its edges") {
    cl::Project p = cl::parse_project(
        "[mirror]\ndiameter = 150\nfocal = 1200\n[screen]\nedges = 0, 30, 45, 56, 66, 75\n");
    REQUIRE(p.zones.size() == 5);
    CHECK_THAT(p.zones[1].inner, WithinAbs(30, 1e-12));
    CHECK_THAT(p.zones[1].outer, WithinAbs(45, 1e-12));
}

TEST_CASE("mistakes in a mirror file say where they are") {
    CHECK(message("[mirror]\nfocal = 1200\n") == "line 1: [mirror] needs a diameter");
    CHECK(message("[mirror]\ndiameter = 150\n") ==
          "line 1: [mirror] gives the focal length or the focal ratio, one of them");
    CHECK(message("[mirror]\ndiameter = big\nfocal = 1200\n") ==
          "line 2: diameter: \"big\" is not a length");
    CHECK(message("[mirror]\ndiameter = 150\nfocal = 1200\nglass = crown\n")
              .starts_with("line 4: no glass \"crown\""));
    CHECK(message("[mirror]\ndiameter = 150\nfocal = 100\n") ==
          "line 1: a focal length shorter than the diameter is faster than f/1");
    CHECK(message("[mirror]\ndiameter = 150\nfocal = 1200\n[screen]\nzones = 4.5\n") ==
          "line 5: zones: a whole number");
    CHECK(message("[mirror]\ndiameter = 150\nfocal = 1200\n[screen]\nedges = 0, 50, 40, 75\n")
              .starts_with("line 5: edges: the zones' edges run outwards"));
    CHECK(message("[mirror]\ndiameter = 150\nfocal = 1200\n[tester]\nsource = laser\n") ==
          "line 5: source: \"laser\" is not moving or fixed");
    CHECK(message("[mirror]\ndiameter = 150\nfocal = 1200\n[eyepiece]\n")
              .starts_with("line 4: [eyepiece] is not a part of a mirror file"));
    CHECK(message("") == "line 1: no [mirror] section");
}

TEST_CASE("a file that cannot be read names itself") {
    try {
        cl::read_project("no/such/mirror.ini");
        FAIL("no throw");
    } catch (const cl::InputError& e) {
        CHECK(std::string(e.what()) == "no/such/mirror.ini: cannot read the file");
    }
}

TEST_CASE("a screen read where it halves each zone's area") {
    cl::Project p = cl::parse_project(
        "[mirror]\ndiameter = 150\nfocal = 1200\n[screen]\nzones = 4\nread at = area\n");
    CHECK(p.zones.front().at == cl::foucault::ReadAt::area);
    CHECK_THROWS_AS(
        cl::parse_project("[mirror]\ndiameter = 150\nfocal = 1200\n[screen]\nread at = edge\n"),
        cl::InputError);
}

TEST_CASE("what a mirror is for") {
    CHECK(cl::parse_project("[mirror]\ndiameter = 150\nfocal = 1200\n").telescope ==
          cl::Project::Telescope::newtonian);
    CHECK(cl::parse_project("[mirror]\ndiameter = 150\nfocal = 600\ntelescope = Cassegrain\n")
              .telescope == cl::Project::Telescope::cassegrain);
    CHECK(message("[mirror]\ndiameter = 150\nfocal = 1200\ntelescope = refractor\n") ==
          "line 4: telescope: \"refractor\" is not newtonian or cassegrain");
}

TEST_CASE("more mistakes, each at its line") {
    const std::string mirror = "[mirror]\ndiameter = 150\nfocal = 1200\n";
    CHECK(message("[mirror]\ndiameter = 150\nfocal = 1200\nconic = steep\n") ==
          "line 4: conic: \"steep\" is not a number");
    CHECK(message(mirror + "[screen]\nedges = 0, 75\n") ==
          "line 5: edges: three edges at least, for two zones");
    // a screen the mirror cannot have is put at the section that asked for it
    CHECK(message(mirror + "[screen]\nzones = 30\n") ==
          "line 4: a Couder screen has two to twenty zones");
    CHECK(message(mirror + "[tester]\nwavelength = 200 nm\n") ==
          "line 5: wavelength: one the eye or a camera sees");
    CHECK(message(mirror + "[tube]\nwall = -3 mm\n") == "line 5: wall: a size of nothing or more");
    CHECK(message(mirror + "[balance]\ncell = -1 kg\n") ==
          "line 5: cell: a weight of nothing or more");
    CHECK(message(mirror + "[mirror]\ndiameter = 100\n") == "line 4: a second [mirror]");
}
