#include "couderline/mask.hpp"

#include <string>

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"
#include "couderline/error.hpp"

namespace {

std::size_t count(const std::string& s, const std::string& what) {
    std::size_t n = 0;
    for (auto at = s.find(what); at != std::string::npos; at = s.find(what, at + 1)) {
        ++n;
    }
    return n;
}

}  // namespace

TEST_CASE("a screen drawn in millimetres") {
    cl::Mirror m{152.4, 1219.2};
    auto z = cl::foucault::screen(m, 5);
    std::string s = cl::mask_svg(m, z, 12, "Garden six & co");
    // the drawing is the mirror plus 15 mm round it, and 30 mm below for the scale bar
    CHECK(
        s.starts_with("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"182.4mm\" "
                      "height=\"212.4mm\" viewBox=\"0 0 182.4 212.4\">\n"));
    CHECK(s.find("<title>Garden six &amp; co</title>") != std::string::npos);
    CHECK(count(s, "<path ") == 10);
    CHECK(count(s, "<text ") == 6);
    CHECK(s.find("width=\"100\" height=\"2\"") != std::string::npos);
    CHECK(s.ends_with("</svg>\n"));
}

TEST_CASE("one window's outline") {
    // a window on the right of a centre at (100, 100) from 10 to 20 mm, 30 degrees each way
    std::string p = cl::window_path(100, 100, 10, 20, 0, 30);
    CHECK(p.starts_with("M 117.32 110.00 A 20.00 20.00 0 0 0 117.32 90.00 L 108.66 95.00"));
    CHECK(p.ends_with("Z"));
}

TEST_CASE("a small mirror gets a shorter bar") {
    cl::Mirror m{80, 800};
    std::string s = cl::mask_svg(m, cl::foucault::screen(m, 3));
    CHECK(s.find("width=\"50\" height=\"2\"") != std::string::npos);
}

TEST_CASE("screens that cannot be drawn") {
    cl::Mirror m{152.4, 1219.2};
    CHECK_THROWS_AS(cl::mask_svg(m, {}), cl::DesignError);
    CHECK_THROWS_AS(cl::mask_svg(m, cl::foucault::screen(m, 4), 60), cl::DesignError);
}

TEST_CASE("the mask command") {
    auto mirror = cli_test::scratch("mask.ini", cli_test::six_inch);
    auto r = cli_test::run({"mask", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("<title>Couder screen for Garden six</title>") != std::string::npos);
    auto file = cli_test::scratch("mask.svg", "");
    auto w = cli_test::run({"mask", mirror, "--zones", "7", "--out", file});
    CHECK(w.out ==
          "wrote " + file + ": 7 zones; print it at 100% and check the bar against a ruler\n");
    auto bad = cli_test::run({"mask", mirror, "--out", "no/such/dir/mask.svg"});
    CHECK(bad.status == cl::cli::failed);
    CHECK(cli_test::run({"mask", mirror, "--spread", "wide"}).status == cl::cli::usage);
}

TEST_CASE("a mirror's name is safe in the drawing") {
    cl::Mirror m{152.4, 1219.2};
    auto z = cl::foucault::screen(m, 5);
    std::string s = cl::mask_svg(m, z, 12, "<Six> \"big\" & bold");
    CHECK(s.find("<title>&lt;Six&gt; &quot;big&quot; &amp; bold</title>") != std::string::npos);
    CHECK(s.find("<Six>") == std::string::npos);
}
