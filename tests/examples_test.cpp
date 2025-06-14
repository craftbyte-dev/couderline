#include <filesystem>
#include <set>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "cli_support.hpp"
#include "couderline/check.hpp"
#include "couderline/readings.hpp"
#include "couderline/reduction.hpp"
#include "couderline/tolerance.hpp"

using Catch::Matchers::WithinAbs;
using cli_test::run;

namespace {

std::string example(const std::string& name) {
    return std::string(COUDERLINE_EXAMPLES) + "/" + name;
}

const std::vector<std::string> mirrors = {"garden-six/mirror.ini", "ten-inch-f4.ini",
                                          "slow-four.ini", "dall-kirkham-primary.ini"};

}  // namespace

TEST_CASE("every example mirror goes through every command") {
    for (const auto& m : mirrors) {
        INFO(m);
        std::string path = example(m);
        for (const char* cmd :
             {"mirror", "zones", "tolerance", "grind", "design", "worksheet", "field", "eyepiece",
              "sky", "cell", "mask", "sag", "lap", "startest", "mtf"}) {
            INFO(cmd);
            auto r = run({cmd, path});
            CHECK(r.status == cl::cli::ok);
            CHECK(r.err.empty());
        }
    }
}

TEST_CASE("the Newtonians have tubes; the Cassegrain primary does not") {
    CHECK(run({"tube", example("garden-six/mirror.ini")}).status == cl::cli::ok);
    CHECK(run({"tube", example("ten-inch-f4.ini")}).status == cl::cli::ok);
    cl::Project dk = cl::read_project(example("dall-kirkham-primary.ini"));
    CHECK(dk.telescope == cl::Project::Telescope::cassegrain);
    for (const auto& f : cl::check(dk)) {
        CHECK(f.what.find("diagonal") == std::string::npos);
    }
}

TEST_CASE("what each design asks to be queried") {
    CHECK(run({"check", example("garden-six/mirror.ini")}).status == cl::cli::ok);
    CHECK(run({"check", example("slow-four.ini")}).out.find("no parabolising is needed") !=
          std::string::npos);
    // an f/3 primary is a warning for a first mirror, and is the one example that is not one
    CHECK(run({"check", example("dall-kirkham-primary.ini")}).status == cl::cli::findings);
}

TEST_CASE("the Garden six comes in over three nights") {
    cl::Project p = cl::read_project(example("garden-six/mirror.ini"));
    auto nights = cl::foucault::parse_readings(cl::read_file(example("garden-six/readings.csv")),
                                               static_cast<int>(p.zones.size()));
    REQUIRE(nights.size() == 3);
    const double conics[] = {-0.55, -0.88, -0.99};
    for (std::size_t i = 0; i < 3; ++i) {
        INFO(nights[i].label);
        CHECK(nights[i].count.front() == 3);
        auto r =
            cl::foucault::reduce(p.mirror, p.zones, nights[i].zeroed(), p.source, p.wavelength);
        CHECK_THAT(r.conic, WithinAbs(conics[i], 0.03));
    }
    auto first = run({"reduce", example("garden-six/mirror.ini"),
                      example("garden-six/readings.csv"), "--session", "2025-03-29"});
    CHECK(first.status == cl::cli::findings);
    CHECK(first.out.find("undercorrected") != std::string::npos);
    auto last =
        run({"reduce", example("garden-six/mirror.ini"), example("garden-six/readings.csv")});
    CHECK(last.status == cl::cli::ok);
    CHECK(last.out.ends_with("within every tolerance: it is finished, and ready to be coated\n"));
}

TEST_CASE("every file in the examples is one of them") {
    std::set<std::string> have;
    for (const auto& e : std::filesystem::recursive_directory_iterator(COUDERLINE_EXAMPLES)) {
        if (e.is_regular_file()) {
            have.insert(std::filesystem::relative(e.path(), COUDERLINE_EXAMPLES).generic_string());
        }
    }
    std::set<std::string> want(mirrors.begin(), mirrors.end());
    want.insert("garden-six/readings.csv");
    want.insert("ten-inch-readings.csv");
    CHECK(have == want);
}

TEST_CASE("the library is every example mirror") {
    auto r = run({"library", COUDERLINE_EXAMPLES, "--json"});
    // the Dall-Kirkham primary's f/3 is a warning, as the check command says
    CHECK(r.status == cl::cli::findings);
    for (const auto& m : mirrors) {
        CHECK(r.out.find("\"path\": \"" + m + "\"") != std::string::npos);
    }
    CHECK(r.out.find("\"error\"") == std::string::npos);
}

TEST_CASE("the Garden six on its stand") {
    std::string six = example("garden-six/mirror.ini");
    // the heavier eyepiece needs bearings too big to build, which the balance says
    auto b = run({"balance", six});
    CHECK(b.status == cl::cli::findings);
    CHECK(b.out.find("5.01 kg in all, balancing 490 mm up from the bottom") != std::string::npos);
    auto r = run({"rocker", six});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("a 5.0 kg tube on 104 mm bearings, its eyepiece 599 mm out") !=
          std::string::npos);
    CHECK(r.out.find("pads at 56 mm make the two pushes alike at 45 degrees\n") !=
          std::string::npos);
}

TEST_CASE("the Garden six on the bench and under the sky") {
    std::string six = example("garden-six/mirror.ini");
    CHECK(run({"measure", six, "--tape", "2455mm"}).out.find("within one percent") !=
          std::string::npos);
    CHECK(run({"astigmatism", six, "--difference", "0.1mm"}).status == cl::cli::ok);
    CHECK(run({"astigmatism", six, "--difference", "0.3mm", "--turned", "0.2mm"}).status ==
          cl::cli::findings);
    // the fast ten inch figured short of its paraboloid shows it either side of focus
    auto star = run({"startest", example("ten-inch-f4.ini"), "--measured", "-0.6"});
    CHECK(star.status == cl::cli::findings);
    CHECK(star.out.find("under corrected") != std::string::npos);
    CHECK(run({"dew", "--air", "12C", "--humidity", "62%", "--diagonal", "38mm"}).status ==
          cl::cli::ok);
}

TEST_CASE("the ten inch comes back from overcorrection") {
    cl::Project p = cl::read_project(example("ten-inch-f4.ini"));
    auto nights = cl::foucault::parse_readings(cl::read_file(example("ten-inch-readings.csv")),
                                               static_cast<int>(p.zones.size()));
    REQUIRE(nights.size() == 2);
    const double conics[] = {-1.30, -1.03};
    for (std::size_t i = 0; i < 2; ++i) {
        INFO(nights[i].label);
        CHECK(nights[i].count.front() == 2);
        auto r =
            cl::foucault::reduce(p.mirror, p.zones, nights[i].zeroed(), p.source, p.wavelength);
        CHECK_THAT(r.conic, WithinAbs(conics[i], 0.02));
    }
    auto first = run({"reduce", example("ten-inch-f4.ini"), example("ten-inch-readings.csv"),
                      "--session", "2025-06-03"});
    CHECK(first.status == cl::cli::findings);
    CHECK(first.out.find("overcorrected, a conic of -1.30 where -1.00 is wanted: work the edge "
                         "back\n") != std::string::npos);
    auto last = run({"reduce", example("ten-inch-f4.ini"), example("ten-inch-readings.csv")});
    // a fast mirror is held so close that the readings' scatter leaves a zone out
    CHECK(last.status == cl::cli::findings);
    CHECK(last.out.find("conic -1.03; wavefront 1/11.6 wave peak to valley") != std::string::npos);
    CHECK(last.out.find("a zone is out: smooth it with short strokes") != std::string::npos);
}
