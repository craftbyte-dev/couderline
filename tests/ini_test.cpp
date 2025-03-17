#include "couderline/ini.hpp"

#include <catch2/catch_test_macros.hpp>

#include "couderline/error.hpp"

namespace {

std::string message(std::string_view text) {
    try {
        cl::ini::parse(text);
    } catch (const cl::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("sections and keys") {
    auto s = cl::ini::parse(
        "# a six inch\n[Mirror]\nDiameter = 6 in\nfocal = 48in\n\n[screen]\nzones = 6\n");
    REQUIRE(s.size() == 2);
    CHECK(s[0].name() == "mirror");
    CHECK(s[0].get("diameter") == "6 in");
    CHECK(s[0].line("focal") == 4);
    CHECK(s[0].keys() == std::vector<std::string>{"diameter", "focal"});
    CHECK(s[1].get("zones") == "6");
    CHECK(s[1].get("hole", "0") == "0");
}

TEST_CASE("comments after a value, and a hash that belongs to it") {
    auto s =
        cl::ini::parse("[mirror]   # the blank\nglass = pyrex ; from the kit\nname = Blank #2\n");
    CHECK(s[0].get("glass") == "pyrex");
    CHECK(s[0].get("name") == "Blank #2");
    CHECK(cl::ini::uncomment("a #") == "a ");
}

TEST_CASE("a byte order mark and Windows line ends") {
    auto s = cl::ini::parse("\xEF\xBB\xBF[mirror]\r\ndiameter = 150\r\n");
    REQUIRE(s.size() == 1);
    CHECK(s[0].get("diameter") == "150");
}

TEST_CASE("only the keys a section takes") {
    auto s = cl::ini::parse("[mirror]\ndiameter = 150\ncolour = blue\n");
    try {
        s[0].only({"diameter", "focal"});
        FAIL("no throw");
    } catch (const cl::InputError& e) {
        CHECK(std::string(e.what()) ==
              "line 3: [mirror] has no key colour; it takes diameter, focal");
    }
}

TEST_CASE("mistakes say where they are") {
    CHECK(message("diameter = 150\n") == "line 1: a key before any [section]");
    CHECK(message("[mirror\n") == "line 1: a section is written [name], not [mirror");
    CHECK(message("[mirror]\ndiameter 150\n") ==
          "line 2: a line is written key = value, not diameter 150");
    CHECK(message("[mirror]\nfocal = 1\n\nfocal = 2\n") ==
          "line 4: focal is given twice in [mirror]");
    CHECK(message("[mirror]\n= 2\n") == "line 2: a line is written key = value, not = 2");
}
