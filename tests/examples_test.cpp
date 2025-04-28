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
        for (const char* cmd : {"mirror", "zones", "tolerance", "grind", "design", "worksheet",
                                "field", "eyepiece", "sky", "cell", "mask"}) {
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
    CHECK(have == want);
}
