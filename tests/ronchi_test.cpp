#include "couderline/ronchi.hpp"

#include <cmath>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace rc = cl::ronchi;

namespace {

cl::Mirror six() {
    return cl::Mirror{152.4, 1219.2};
}

/// Dark bands met crossing the mirror along a row.
int count(const cl::Mirror& m, const rc::Grating& g, double y) {
    int n = 0;
    bool was = false;
    double r = std::sqrt(m.radius() * m.radius() - y * y);
    for (double x = -r; x <= r; x += 0.01) {
        bool d = rc::dark(m, g, x, y);
        if (d && !was) {
            ++n;
        }
        was = d;
    }
    return n;
}

}  // namespace

TEST_CASE("a grating's period") {
    CHECK_THAT((rc::Grating{100, 0}.period()), WithinAbs(0.254, 1e-12));
    CHECK_THROWS_AS((rc::Grating{0, 0}.period()), cl::DesignError);
}

TEST_CASE("a sphere's bands are straight") {
    cl::Mirror sphere = six();
    sphere.conic = 0;
    rc::Grating g{100, 6};
    for (double x : {-60.0, -20.0, 5.0, 40.0, 70.0}) {
        CHECK(rc::dark(sphere, g, x, 0) == rc::dark(sphere, g, x, 40));
    }
    // 152.4 mm across, 12 / 2438.4 of it at a 0.254 mm period: about 3 bands
    CHECK_THAT(rc::bands(sphere, g), WithinRel(152.4 * 12 / 2438.4 / 0.254, 1e-12));
    int n = count(sphere, g, 0);
    CHECK(n >= 2);
    CHECK(n <= 4);
}

TEST_CASE("a paraboloid's bands bow") {
    cl::Mirror m = six();
    // inside the centre's focus, the edge zones' focus is further out still, so the bands
    // crowd at the edge: more of them along the middle row than near the top
    rc::Grating inside{100, -6};
    CHECK(count(m, inside, 0) >= count(m, inside, 65));
    double x = 60;
    CHECK_THAT(rc::crossing(m, inside, x, 0),
               WithinRel(2 * x * (-6 - x * x / (2 * m.curvature())) / m.curvature(), 1e-12));
}

TEST_CASE("at the centre's focus a sphere shows no bands") {
    cl::Mirror sphere = six();
    sphere.conic = 0;
    rc::Grating at{100, 0};
    CHECK_THAT(rc::bands(sphere, at), WithinAbs(0, 1e-12));
    CHECK_FALSE(rc::dark(sphere, at, 50, 10));
}

TEST_CASE("a ronchigram as a picture") {
    std::string s = rc::svg(six(), rc::Grating{100, -6}, 60);
    CHECK(s.starts_with("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 60 60\""));
    CHECK(s.ends_with("</g>\n</svg>\n"));
    CHECK(s.find("<rect ") != std::string::npos);
    CHECK_THROWS_AS(rc::svg(six(), rc::Grating{100, 6}, 5), cl::DesignError);
}
