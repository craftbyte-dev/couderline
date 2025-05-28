#include "couderline/lap.hpp"

#include <cmath>
#include <string>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "couderline/error.hpp"

using Catch::Approx;

namespace {
cl::Mirror six() {
    return {152.4, 1219.2};
}

std::size_t count(const std::string& s, const std::string& what) {
    std::size_t n = 0;
    for (auto at = s.find(what); at != std::string::npos; at = s.find(what, at + 1)) {
        ++n;
    }
    return n;
}
}  // namespace

TEST_CASE("a six inch lap's facets and channels") {
    auto l = cl::lap(six());
    CHECK(l.facet == 22);
    CHECK(l.channel == 3.5);
    CHECK(l.offset == Approx(25.5 / 4));
    CHECK(l.whole + l.part == static_cast<int>(l.facets.size()));
    CHECK(l.whole > 15);
}

TEST_CASE("no channel runs through the centre") {
    auto l = cl::lap(six());
    bool on_a_facet = false;
    for (const auto& f : l.facets) {
        if (std::abs(f.x) < l.facet / 2 && std::abs(f.y) < l.facet / 2) {
            on_a_facet = true;
        }
    }
    CHECK(on_a_facet);
}

TEST_CASE("the pitch covers about the share of the lap the grid leaves it") {
    auto m = six();
    auto l = cl::lap(m);
    double disc = 3.14159265358979 * m.radius() * m.radius();
    double share = std::pow(l.facet / (l.facet + l.channel), 2);
    CHECK(l.area < disc);
    CHECK(l.area / disc == Approx(share).epsilon(0.08));
    CHECK(l.grams == Approx(l.area * 6 / 1000 * cl::pitch_density));
    for (const auto& f : l.facets) {
        CHECK(f.inside >= cl::smallest_part);
        CHECK(f.inside <= 1 + 1e-9);
    }
}

TEST_CASE("facets and channels may be given") {
    auto l = cl::lap(six(), 25, 4, 8);
    CHECK(l.facet == 25);
    CHECK(l.channel == 4);
    CHECK(l.thickness == 8);
    // a big mirror's facets are held to 40 mm, a small one's to 12
    CHECK(cl::lap({406.4, 1828.8}).facet == 40);
    CHECK(cl::lap({76.2, 700}).facet == 12);
}

TEST_CASE("the pitch for the room") {
    CHECK(cl::pitch_grade(14) == 55);
    CHECK(cl::pitch_grade(21) == 64);
    CHECK(cl::pitch_grade(27) == 73);
    CHECK_THROWS_AS(cl::pitch_grade(60), cl::DesignError);
}

TEST_CASE("the lap drawn as a pattern") {
    auto l = cl::lap(six());
    auto svg = cl::lap_svg(l);
    CHECK(svg.rfind("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"172.4mm\"", 0) == 0);
    CHECK(count(svg, "<rect ") == l.facets.size());
    CHECK(svg.find("clip-path=\"url(#edge)\"") != std::string::npos);
    CHECK(svg.substr(svg.size() - 7) == "</svg>\n");
}

TEST_CASE("laps that cannot be made") {
    CHECK_THROWS_AS(cl::lap(six(), 20, 20), cl::DesignError);
    CHECK_THROWS_AS(cl::lap(six(), 60), cl::DesignError);
    CHECK_THROWS_AS(cl::lap(six(), 0, 0, 0), cl::DesignError);
}
