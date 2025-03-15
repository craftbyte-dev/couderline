#include "couderline/text.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
namespace tx = cl::text;

TEST_CASE("trimming and splitting") {
    CHECK(tx::trim("  a b \t\r") == "a b");
    CHECK(tx::split("1, 2 ,3", ',') == std::vector<std::string>{"1", "2", "3"});
    CHECK(tx::split("a,,b", ',') == std::vector<std::string>{"a", "", "b"});
    CHECK(tx::split("  ", ',').empty());
    CHECK(tx::lower("Pyrex") == "pyrex");
}

TEST_CASE("plain numbers and what is not one") {
    CHECK_THAT(*tx::number(" 12.5 "), WithinAbs(12.5, 1e-15));
    CHECK_THAT(*tx::number("-0.25"), WithinAbs(-0.25, 1e-15));
    CHECK_THAT(*tx::number("1.5e-3"), WithinAbs(0.0015, 1e-15));
    CHECK_THAT(*tx::number("+3."), WithinAbs(3, 1e-15));
    CHECK_THAT(*tx::number(".5"), WithinAbs(0.5, 1e-15));
    for (const char* bad : {"", "nan", "inf", "Infinity", "0x1p3", "1e", "1e999", "1.2.3", "12f",
                            "--1", "1 2", "."}) {
        INFO(bad);
        CHECK_FALSE(tx::number(bad).has_value());
    }
}

TEST_CASE("fixed places without a negative zero") {
    CHECK(tx::fixed(1.2345, 2) == "1.23");
    CHECK(tx::fixed(-0.0001, 2) == "0.00");
    CHECK(tx::fixed(-1.5, 1) == "-1.5");
}

TEST_CASE("a table lines up its columns") {
    tx::Table t({"zone", "radius", "reading"});
    t.row({"1", "19.1", "0.000"});
    t.row({"12", "73.4", "-1.234"});
    t.row({"edge", "76.2", ""});
    CHECK(t.str() ==
          "zone  radius  reading\n"
          "1       19.1    0.000\n"
          "12      73.4   -1.234\n"
          "edge    76.2\n");
    CHECK_THROWS_AS(t.row({"too", "few"}), cl::InputError);
}
