#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

using cli_test::run;

TEST_CASE("one eyepiece and a set") {
    auto mirror = cli_test::scratch("eye.ini", cli_test::six_inch);
    auto one = run({"eyepiece", mirror, "--eyepiece", "25mm", "--apparent", "52"});
    CHECK(one.status == cl::cli::ok);
    CHECK(one.out == "49 power, a 3.1 mm exit pupil, 1.07 degrees of sky\n");
    auto set = run({"eyepiece", mirror});
    CHECK(set.out.starts_with("powers worth using: 22 to 305\n"));
    CHECK(set.out.find("\n55 mm        22         6.9                 2.26\n") !=
          std::string::npos);
    auto high = run({"eyepiece", mirror, "--eyepiece", "3mm", "--barlow", "2"});
    CHECK(high.status == cl::cli::findings);
    auto wide = run({"eyepiece", mirror, "--eyepiece", "60mm"});
    CHECK(wide.status == cl::cli::findings);
    CHECK(wide.out.find("wider than a dark adapted eye's") != std::string::npos);
}

TEST_CASE("the six inch on the sky") {
    auto mirror = cli_test::scratch("sky.ini", cli_test::six_inch);
    auto r = run({"sky", mirror, "--obstruction", "0.25", "--coating", "aluminium"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("Dawes's limit, arc seconds       0.76") != std::string::npos);
    CHECK(r.out.find("faintest star                    13.5") != std::string::npos);
    CHECK(r.out.find("aperture for the same contrast    114") != std::string::npos);
    CHECK(r.out.find("light reaching the eye           0.69") != std::string::npos);
    CHECK(run({"sky", mirror, "--coating", "gold"}).status == cl::cli::failed);
    CHECK(run({"sky", mirror, "--obstruction", "0.8"}).status == cl::cli::failed);
}

TEST_CASE("the field of a slow mirror and a fast one") {
    auto slow = run({"field", "--diameter", "6in", "--focal-ratio", "8"});
    CHECK(slow.out.starts_with("coma free field 7.33 mm across at the focus"));
    CHECK(slow.out.find("coma corrector") == std::string::npos);
    auto fast = run({"field", "--diameter", "10in", "--focal-ratio", "4"});
    CHECK(fast.out.find("collimate to within 0.46 mm") != std::string::npos);
    CHECK(fast.out.ends_with(
        "a mirror this fast wants a coma corrector for wide fields and cameras\n"));
}
