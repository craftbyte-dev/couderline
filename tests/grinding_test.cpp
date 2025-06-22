#include "couderline/grinding.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE("grits by the names they are sold under") {
    CHECK(cl::grit("#80").microns == 180);
    CHECK(cl::grit("80").microns == 180);
    CHECK(cl::grit("9 micron").microns == 9);
    CHECK(cl::grit("5um").microns == 5);
    CHECK_THROWS_AS(cl::grit("1000"), cl::InputError);
    for (std::size_t i = 1; i < cl::grits().size(); ++i) {
        CHECK(cl::grits()[i].microns < cl::grits()[i - 1].microns);
    }
}

TEST_CASE("a six inch f/8 from a flat blank") {
    cl::Mirror m{152.4, 1219.2};
    auto s = cl::schedule(m);
    // a 1.2 mm curve is hogged with #80, then every grit down to 3 microns
    REQUIRE(s.size() == 9);
    CHECK(s.front().grit.name == "80");
    CHECK_THAT(s.front().depth, WithinAbs(m.sagitta(), 1e-12));
    CHECK(s.front().wets == 48);
    // #120 takes out three times the #80 pits
    CHECK_THAT(s[1].depth, WithinAbs(0.54, 1e-12));
    CHECK(s.back().grit.name == "3um");
    CHECK(s.back().done_when.find("no pit") != std::string::npos);
}

TEST_CASE("where to start") {
    cl::Mirror deep{300, 1200};
    CHECK(cl::schedule(deep).front().grit.name == "60");
    cl::Mirror m{152.4, 1219.2};
    // most of the curve cut already: carry on with #120
    auto rest = cl::schedule(m, 0.9);
    CHECK(rest.front().grit.name == "120");
    CHECK(rest.size() == 8);
    CHECK(cl::total_wets(rest) < cl::total_wets(cl::schedule(m)));
}

TEST_CASE("a bigger mirror takes longer") {
    cl::Mirror six{152.4, 1219.2};
    cl::Mirror ten{254, 2032};
    CHECK_THAT(cl::rate(cl::grit("80"), 254),
               WithinRel(cl::rate(cl::grit("80"), 152.4) * 0.36, 1e-9));
    CHECK(cl::total_wets(cl::schedule(ten)) > 2 * cl::total_wets(cl::schedule(six)));
}

TEST_CASE("schedules that cannot be") {
    cl::Mirror m{152.4, 1219.2};
    CHECK_THROWS_AS(cl::schedule(m, -0.1), cl::DesignError);
    CHECK_THROWS_AS(cl::schedule(m, 5), cl::DesignError);
    CHECK_THROWS_AS(cl::rate(cl::grit("80"), 0), cl::DesignError);
}

TEST_CASE("the grit a stage takes") {
    CHECK(cl::grit_per_wet(152.4) == Catch::Approx(2.5));
    CHECK(cl::grit_per_wet(304.8) == Catch::Approx(5));
    cl::Stage s{cl::grit("80"), 1.191, 48, ""};
    // 48 wets of 2.5 g with a fifth over is 144 g, bought to the next 5 g
    CHECK(cl::grit_for(s, 152.4) == 145);
    CHECK_THROWS_AS(cl::grit_per_wet(0), cl::DesignError);
}

TEST_CASE("the glass hogging and smoothing take out") {
    cl::Mirror m{152.4, 1219.2};
    m.glass = "pyrex";
    double h = m.sagitta();
    double a = m.radius();
    double density = cl::glass("pyrex").density;
    cl::Stage hog{cl::grit("80"), h, 48, ""};
    double cap = 3.14159265358979 * h * (3 * a * a + h * h) / 6;
    CHECK(cl::glass_for(m, hog, true) == Catch::Approx(cap * density / 1000));
    // half hogged already, less is left, and none past the curve wanted
    CHECK(cl::glass_for(m, hog, true, h / 2) < cl::glass_for(m, hog, true) * 0.8);
    CHECK(cl::glass_for(m, hog, true, h * 2) == Catch::Approx(0).margin(1e-12));
    cl::Stage fine{cl::grit("220"), 0.345, 24, ""};
    CHECK(cl::glass_for(m, fine, false) ==
          Catch::Approx(3.14159265358979 * a * a * 0.345 * density / 1000));
}
