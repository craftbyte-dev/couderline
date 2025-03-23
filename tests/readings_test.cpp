#include "couderline/readings.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
namespace fc = cl::foucault;

namespace {

std::string message(std::string_view text, int zones = 3) {
    try {
        fc::parse_readings(text, zones);
    } catch (const cl::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("one night, each zone read three times") {
    auto s = fc::parse_readings(
        "# six inch, second night\nzone,2025-03-08\n1,1.10\n1,1.12\n1,1.08\n2,1.50\n2,1.52\n"
        "3,2.05\n",
        3);
    REQUIRE(s.size() == 1);
    CHECK(s[0].label == "2025-03-08");
    CHECK_THAT(s[0].mean[0], WithinAbs(1.10, 1e-12));
    CHECK_THAT(s[0].spread[0], WithinAbs(0.02, 1e-12));
    CHECK(s[0].count == std::vector<int>{3, 2, 1});
    CHECK_THAT(s[0].spread[2], WithinAbs(0, 1e-15));
    auto z = s[0].zeroed();
    CHECK_THAT(z[0], WithinAbs(0, 1e-15));
    CHECK_THAT(z[2], WithinAbs(0.95, 1e-12));
}

TEST_CASE("several nights side by side, one in inches") {
    auto s = fc::parse_readings("zone,first,second (in)\n1,0,0\n2,0.5,0.02\n3,1.0,\n3,,0.04\n", 3);
    REQUIRE(s.size() == 2);
    CHECK(s[1].label == "second");
    CHECK_THAT(s[1].mean[1], WithinAbs(0.508, 1e-12));
    CHECK_THAT(s[1].mean[2], WithinAbs(1.016, 1e-12));
    CHECK(s[1].count[2] == 1);
}

TEST_CASE("a session without a label is numbered") {
    auto s = fc::parse_readings("zone,\n1,0\n2,0.1\n", 2);
    CHECK(s[0].label == "session 1");
}

TEST_CASE("readings that cannot be taken") {
    CHECK(message("") == "line 1: no readings");
    CHECK(message("reading\n1,0\n") == "line 1: the heading is zone and a column for each session");
    CHECK(message("zone,a (furlong)\n") == "line 1: \"furlong\" is not a unit of length");
    CHECK(message("zone,a\n4,0\n") == "line 2: \"4\" is not a zone from 1 to 3");
    CHECK(message("zone,a\n1.5,0\n") == "line 2: \"1.5\" is not a zone from 1 to 3");
    CHECK(message("zone,a\n1,deep\n") == "line 2: \"deep\" is not a reading");
    CHECK(message("zone,a\n1,0,0\n") == "line 2: more cells than the heading has columns");
    CHECK(message("zone,a\n1,0\n2,0\n") == "line 1: a has no reading of zone 3");
    CHECK_THROWS_AS(fc::parse_readings("zone,a\n1,0\n", 1), cl::InputError);
}
