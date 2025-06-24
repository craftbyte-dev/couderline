#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"
#include "couderline/units.hpp"
#include "couderline/version.hpp"

using cli_test::run;

TEST_CASE("help, version and words that are not commands") {
    auto help = run({"help"});
    CHECK(help.status == cl::cli::ok);
    CHECK(help.out.find("  mirror      a mirror's geometry") != std::string::npos);
    CHECK(run({"--version"}).out == std::string("couderline ") + cl::version + "\n");
    auto one = run({"help", "mirror"});
    CHECK(one.out.starts_with("usage: couderline mirror (FILE | --diameter D"));
    CHECK(run({"mirror", "--help"}).out == one.out);
    CHECK(run({}).status == cl::cli::usage);
    auto none = run({"levitate"});
    CHECK(none.status == cl::cli::usage);
    CHECK(none.err.starts_with("couderline: no command levitate\n"));
    CHECK(run({"help", "levitate"}).status == cl::cli::usage);
}

TEST_CASE("a mirror from its figures") {
    auto r = run({"mirror", "--diameter", "6in", "--focal-ratio", "8"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with(
        "152.4 mm f/8.00, focal length 1219.2 mm, radius of curvature 2438.4 mm\n"));
    CHECK(r.out.find("sagitta 1.191 mm") != std::string::npos);
    CHECK(r.out.find("departs 291 nm from the sphere at the edge, 73 nm from the best sphere") !=
          std::string::npos);
    CHECK(r.out.find("the conic must be held within 0.95 of -1.00") != std::string::npos);
}

TEST_CASE("a mirror from its file") {
    auto path = cli_test::scratch("six.ini", cli_test::six_inch);
    auto r = run({"mirror", path});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.starts_with("Garden six\n152.4 mm f/8.00"));
    CHECK(r.out.find("pyrex blank 25.4 mm thick, 6.0 to 1, 1.01 kg") != std::string::npos);
}

TEST_CASE("a small slow mirror needs no figuring") {
    auto r = run({"mirror", "--diameter", "4in", "--focal", "40in"});
    CHECK(r.out.find("a sphere is within a quarter wave of it") != std::string::npos);
}

TEST_CASE("mirrors given wrongly") {
    auto both = run({"mirror", "x.ini", "--diameter", "6in"});
    CHECK(both.status == cl::cli::usage);
    CHECK(both.err.starts_with("couderline mirror: give a mirror file or the mirror's figures"));
    CHECK(run({"mirror", "--diameter", "6in"}).status == cl::cli::usage);
    CHECK(run({"mirror", "--diameter", "6in", "--focal", "48in", "--focal-ratio", "8"}).status ==
          cl::cli::usage);
    CHECK(run({"mirror", "--diameter", "big", "--focal-ratio", "8"})
              .err.starts_with("couderline mirror: --diameter: \"big\" is not a length"));
    CHECK(run({"mirror", "--diameter", "6in", "--focal-ratio", "eight"}).status == cl::cli::usage);
    CHECK(run({"mirror", "--diameter", "6in", "--focal-ratio", "8", "--shiny"})
              .err.starts_with("couderline mirror: no option --shiny"));
    CHECK(run({"mirror", "--diameter", "6in", "--focal-ratio", "0.5"}).status == cl::cli::failed);
    auto missing = run({"mirror", "no/such.ini"});
    CHECK(missing.status == cl::cli::failed);
    CHECK(missing.err == "couderline mirror: no/such.ini: cannot read the file\n");
}

TEST_CASE("a mirror and its zones as JSON") {
    auto m = run({"mirror", "--diameter", "6in", "--focal-ratio", "8", "--json"});
    CHECK(m.status == cl::cli::ok);
    CHECK(m.out.find("\"kind\": \"mirror\"") != std::string::npos);
    CHECK(m.out.find("\"focalRatio\": 8.0,") != std::string::npos);
    CHECK(m.out.find("\"sphereWillDo\": false") != std::string::npos);
    auto z = run({"zones", "--diameter", "6in", "--focal-ratio", "8", "--zones", "4", "--json"});
    CHECK(z.out.find("\"kind\": \"zones\",\n  \"source\": \"moving\",\n  \"zones\": [") !=
          std::string::npos);
    CHECK(z.out.find("\"inner\": 0.0,") != std::string::npos);
}

TEST_CASE("a sag table across the six inch") {
    auto mirror = cli_test::scratch("sag.ini", cli_test::six_inch);
    auto r = run({"sag", mirror, "--steps", "4"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("radius   depth  sphere  departure nm  from best nm   waves\n") !=
          std::string::npos);
    CHECK(r.out.find("  76.2  1.1906  1.1909         290.8           0.0   0.000\n") !=
          std::string::npos);
    CHECK(r.out.find("best sphere: radius of curvature 2439.0 mm, 0.595 mm longer") !=
          std::string::npos);
    CHECK(r.out.find("takes off 72 nm at most, at 57.1 mm from the centre") != std::string::npos);
}

TEST_CASE("a sag table as JSON, and steps it refuses") {
    auto r = run({"sag", "--diameter", "6in", "--focal-ratio", "8", "--steps", "2", "--json"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("\"kind\": \"sag\",\n  \"conic\": -1.0,\n  \"bestSphere\": 2438.99") !=
          std::string::npos);
    CHECK(run({"sag", "--diameter", "6in", "--focal-ratio", "8", "--steps", "2.5"}).status ==
          cl::cli::usage);
    CHECK(run({"sag", "--diameter", "6in", "--focal-ratio", "8", "--steps", "0"}).status ==
          cl::cli::usage);
}

TEST_CASE("a whole number option is checked before it is made a whole number") {
    // a number past what an int holds is refused, not wrapped round to something else
    for (const char* huge : {"1e20", "3e9", "-3e9", "nan"}) {
        auto zones = run({"zones", "--diameter", "6in", "--focal-ratio", "8", "--zones", huge});
        CHECK(zones.status == cl::cli::usage);
        // nan is not a number at all, and is refused as one before its range is looked at
        CHECK(zones.err.find(std::string(huge) == "nan"
                                 ? "--zones takes a number, not nan"
                                 : "--zones: a whole number from 2 to 20") != std::string::npos);
        CHECK(run({"cell", "--diameter", "6in", "--focal-ratio", "8", "--points", huge}).status ==
              cl::cli::usage);
        CHECK(run({"ronchi", "--diameter", "6in", "--focal-ratio", "8", "--pixels", huge}).status ==
              cl::cli::usage);
    }
    CHECK(run({"zones", "--diameter", "6in", "--focal-ratio", "8", "--zones", "5.5"}).status ==
          cl::cli::usage);
    CHECK(run({"zones", "--diameter", "6in", "--focal-ratio", "8", "--zones", "20"}).status ==
          cl::cli::ok);
}

TEST_CASE("an option is given as --name value or --name=value") {
    CHECK(run({"zones", "--diameter=6in", "--focal-ratio=8"}).status == cl::cli::ok);
    auto bare = run({"zones", "--focal-ratio", "8", "--diameter"});
    CHECK(bare.status == cl::cli::usage);
    CHECK(bare.err.find("--diameter needs a value") != std::string::npos);
    auto empty = run({"zones", "--diameter=", "--focal-ratio", "8"});
    CHECK(empty.status == cl::cli::usage);
    CHECK(empty.err.find("--diameter needs a value") != std::string::npos);
}

TEST_CASE("any command shows its lengths in inches when asked") {
    auto mirror = cli_test::scratch("inches.ini", cli_test::six_inch);
    auto in = run({"mirror", mirror, "--inches"});
    CHECK(in.status == cl::cli::ok);
    CHECK(in.out.find("6.00 in f/8.00, focal length 48.00 in, radius of curvature 96.00 in\n") !=
          std::string::npos);
    CHECK(run({"measure", "--tape", "2438.4", "--inches"}).out ==
          "radius of curvature 96.00 in give or take 0.04 in, focal length 48.00 in\n");
    // and the next command is back in millimetres
    CHECK(run({"mirror", mirror}).out.find("152.4 mm f/8.00") != std::string::npos);
    CHECK(run({"help"}).out.find("Any command given --inches shows\nits lengths in inches.") !=
          std::string::npos);
}

TEST_CASE("a command that fails in inches leaves millimetres behind it") {
    CHECK(run({"mirror", "--diameter", "6in", "--inches"}).status == cl::cli::usage);
    CHECK(cl::units::mm(10) == "10.0 mm");
}

TEST_CASE("three designs side by side") {
    std::string ex = COUDERLINE_EXAMPLES;
    auto r = run({"compare", ex + "/garden-six/mirror.ini", ex + "/ten-inch-f4.ini",
                  ex + "/dall-kirkham-primary.ini"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.rfind("                        Garden six  Ten inch f/4  Dall-Kirkham primary\n",
                      0) == 0);
    CHECK(r.out.find("a sphere is off, waves  0.26        3.52          6.58\n") !=
          std::string::npos);
    CHECK(r.out.find("diameters agree to      0.14 mm     0.04 mm") != std::string::npos);
    CHECK(r.out.find("tube length             1291.4 mm   1149.6 mm     a Cassegrain's\n") !=
          std::string::npos);
}

TEST_CASE("compare as JSON, in inches, and with too few or too many") {
    std::string six = std::string(COUDERLINE_EXAMPLES) + "/garden-six/mirror.ini";
    std::string four = std::string(COUDERLINE_EXAMPLES) + "/slow-four.ini";
    auto j = run({"compare", six, four, "--json"});
    CHECK(j.out.find("\"name\": \"Garden six\",\n      \"diameter\": 152.4") != std::string::npos);
    CHECK(j.out.find("\"name\": \"Slow four\"") != std::string::npos);
    CHECK(run({"compare", six, four, "--inches"})
              .out.find("diameter                6.00 in     4.00 in") != std::string::npos);
    CHECK(run({"compare", six}).status == cl::cli::usage);
    CHECK(run({"compare", six, six, six, six, six}).status == cl::cli::usage);
}
