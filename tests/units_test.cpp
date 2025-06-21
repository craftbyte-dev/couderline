#include "couderline/units.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "couderline/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
using cl::units::Kind;

TEST_CASE("lengths in the units a mirror maker uses") {
    CHECK_THAT(cl::units::parse("150", Kind::length), WithinAbs(150, 1e-12));
    CHECK_THAT(cl::units::parse("6in", Kind::length), WithinAbs(152.4, 1e-12));
    CHECK_THAT(cl::units::parse("6 in", Kind::length), WithinAbs(152.4, 1e-12));
    CHECK_THAT(cl::units::parse("1.2m", Kind::length), WithinAbs(1200, 1e-9));
    CHECK_THAT(cl::units::parse("4 ft", Kind::length), WithinAbs(1219.2, 1e-9));
    CHECK_THAT(cl::units::parse("12.5 um", Kind::length), WithinAbs(0.0125, 1e-15));
    CHECK_THAT(cl::units::parse("1.5e2 mm", Kind::length), WithinAbs(150, 1e-12));
}

TEST_CASE("angles default to degrees") {
    CHECK_THAT(cl::units::parse("1", Kind::angle), WithinRel(3.14159265358979 / 180, 1e-12));
    CHECK_THAT(cl::units::parse("60 arcmin", Kind::angle),
               WithinRel(cl::units::parse("1 deg", Kind::angle), 1e-12));
    CHECK_THAT(cl::units::parse("1 arcsec", Kind::angle), WithinRel(cl::units::arcsecond, 1e-12));
}

TEST_CASE("wavelengths and temperatures") {
    CHECK_THAT(cl::units::parse("550", Kind::wavelength), WithinAbs(550, 1e-12));
    CHECK_THAT(cl::units::parse("0.55 um", Kind::wavelength), WithinAbs(550, 1e-9));
    CHECK_THAT(cl::units::parse("68 F", Kind::temperature), WithinAbs(20, 1e-12));
    CHECK_THAT(cl::units::parse("-5C", Kind::temperature), WithinAbs(-5, 1e-12));
}

TEST_CASE("a quantity written back in another unit") {
    double six = cl::units::parse("6 in", Kind::length);
    CHECK_THAT(cl::units::express(six, "in", Kind::length), WithinAbs(6, 1e-12));
    CHECK_THAT(cl::units::express(20, "F", Kind::temperature), WithinAbs(68, 1e-12));
    CHECK(cl::units::knows("cm", Kind::length));
    CHECK_FALSE(cl::units::knows("kg", Kind::length));
    CHECK_THROWS_AS(cl::units::express(1, "parsec", Kind::length), cl::InputError);
}

TEST_CASE("what is not a quantity says so") {
    for (const char* bad : {"", "mm", "six inches", "6 kg", "1e999", "nan", "1..2"}) {
        INFO(bad);
        CHECK_THROWS_AS(cl::units::parse(bad, Kind::length), cl::InputError);
    }
    try {
        cl::units::parse("6 kg", Kind::length);
    } catch (const cl::InputError& e) {
        CHECK(std::string(e.what()) == "\"6 kg\" is not a length");
    }
}

TEST_CASE("small lengths as they are talked about on glass") {
    CHECK(cl::units::mm(152.44) == "152.4 mm");
    CHECK(cl::units::mm(-0.01) == "0.0 mm");
    CHECK(cl::units::fine(0.000137) == "137 nm");
    CHECK(cl::units::fine(0.0025) == "2.50 um");
}

TEST_CASE("lengths shown in inches for as long as asked") {
    CHECK(cl::units::mm(152.4) == "152.4 mm");
    {
        cl::units::ShowLengths in(cl::units::Lengths::inches);
        CHECK(cl::units::shown_lengths() == cl::units::Lengths::inches);
        CHECK(cl::units::mm(152.4) == "6.00 in");
        CHECK(cl::units::mm(-0.1) == "0.00 in");
        {
            cl::units::ShowLengths back(cl::units::Lengths::millimetres);
            CHECK(cl::units::mm(25.4) == "25.4 mm");
        }
        CHECK(cl::units::mm(25.4) == "1.00 in");
    }
    CHECK(cl::units::mm(152.4) == "152.4 mm");
    CHECK(cl::units::shown_lengths() == cl::units::Lengths::millimetres);
}
