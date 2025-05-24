#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"
#include "couderline/error.hpp"
#include "couderline/project.hpp"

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

TEST_CASE("the eyepieces in the box") {
    std::string text =
        std::string(cli_test::six_inch) +
        "[eyepieces]\nplossl 25 = 25 mm, 52 deg\nwide 15 = 15 mm, 82 deg, stop 21 mm\n"
        "barlowed 6 = 6 mm, 50 deg, barlow 2\nold 40 = 40 mm, 44\n";
    auto r = run({"eyepiece", cli_test::scratch("box.ini", text)});
    CHECK(r.status == cl::cli::ok);
    CHECK(
        r.out.starts_with("eyepiece    power  exit pupil  true field\n"
                          "plossl 25      49         3.1        1.07\n"));
    CHECK(r.out.find("\nwide 15        81         1.9        0.99\n") != std::string::npos);
    CHECK(r.out.find("\nbarlowed 6    406         0.4        0.12  too high\n") !=
          std::string::npos);
    // the box is listed whatever it holds; one eyepiece is still asked for by --eyepiece
    auto one = run({"eyepiece", cli_test::scratch("box2.ini", text), "--eyepiece", "10mm"});
    CHECK(one.out.starts_with("122 power"));
}

TEST_CASE("eyepieces written wrongly") {
    std::string base = std::string(cli_test::six_inch) + "[eyepieces]\n";
    CHECK_THROWS_AS(cl::parse_project(base + "x = big\n"), cl::InputError);
    CHECK_THROWS_AS(cl::parse_project(base + "x = 25 mm, 200 deg\n"), cl::InputError);
    CHECK_THROWS_AS(cl::parse_project(base + "x = 25 mm, barlow lots\n"), cl::InputError);
    CHECK_THROWS_AS(cl::parse_project(base + "x = 25 mm, barlow 0.5\n"), cl::InputError);
}

TEST_CASE("the sky as JSON") {
    auto r = run({"sky", "--diameter", "6in", "--focal-ratio", "8", "--obstruction", "0.25",
                  "--coating", "enhanced", "--json"});
    CHECK(r.out.find("\"kind\": \"sky\",\n  \"dawes\": 0.7611548556") != std::string::npos);
    CHECK(r.out.find("\"throughput\": ") != std::string::npos);
}

TEST_CASE("the MTF of an obstructed six inch") {
    auto r = run({"mtf", "--diameter", "6in", "--focal-ratio", "8", "--obstruction", "0.25",
                  "--rms", "0.05", "--steps", "10"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("cutoff  per arcsec  clear  obstructed  figured\n") != std::string::npos);
    CHECK(r.out.find("  0.50       0.672  0.391       0.354    0.327\n") != std::string::npos);
    CHECK(r.out.find("the cutoff is 1.343 cycles an arcsecond at 550 nm\n") != std::string::npos);
    CHECK(r.out.find("cost most at 0.30 of the cutoff, detail of 2.48 arcseconds: 0.80") !=
          std::string::npos);
}

TEST_CASE("a clear perfect mirror costs nothing, and a rough one is flagged") {
    auto clear = run({"mtf", "--diameter", "6in", "--focal-ratio", "8"});
    CHECK(clear.out.find("cost most") == std::string::npos);
    auto rough = run({"mtf", "--diameter", "6in", "--focal-ratio", "8", "--rms", "0.25"});
    CHECK(rough.out.find("only a rough guide") != std::string::npos);
    auto j = run({"mtf", "--diameter", "6in", "--focal-ratio", "8", "--steps", "2", "--json"});
    CHECK(j.out.find("\"kind\": \"mtf\",\n  \"obstruction\": 0.0,") != std::string::npos);
    CHECK(run({"mtf", "--diameter", "6in", "--focal-ratio", "8", "--steps", "1"}).status ==
          cl::cli::usage);
    CHECK(run({"mtf", "--diameter", "6in", "--focal-ratio", "8", "--obstruction", "1.2"}).status ==
          cl::cli::failed);
}
