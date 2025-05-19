#include "couderline/check.hpp"

#include <string>

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

namespace {

bool says(const std::vector<cl::Finding>& found, cl::Finding::Level level,
          const std::string& part) {
    for (const auto& f : found) {
        if (f.level == level && f.what.find(part) != std::string::npos) {
            return true;
        }
    }
    return false;
}

cl::Project project(const std::string& text) {
    return cl::parse_project(text);
}

}  // namespace

using W = cl::Finding::Level;

TEST_CASE("zones wanted by size and speed") {
    CHECK(cl::zones_wanted(cl::Mirror{152.4, 1219.2}) == 6);
    CHECK(cl::zones_wanted(cl::Mirror{100, 1000}) == 4);
    CHECK(cl::zones_wanted(cl::Mirror{254, 1016}) == 11);
}

TEST_CASE("a sound six inch has little to query") {
    std::string six = std::string(cli_test::six_inch);
    six.replace(six.find("zones = 5"), 9, "zones = 6");
    auto found = cl::check(project(six));
    for (const auto& f : found) {
        CHECK(f.level == W::note);
    }
}

TEST_CASE("a fast thin mirror") {
    auto found =
        cl::check(project("[mirror]\ndiameter = 12 in\nfocal ratio = 3.2\nthickness = 1 in\n"));
    CHECK(says(found, W::warning, "at f/3.2 the figure is hard to make and to test"));
    CHECK(says(found, W::warning, "a blank 12 times as wide as it is thick"));
    CHECK(says(found, W::note, "6 zones leave the figure coarsely read; 13 suit this mirror"));
    CHECK(found.front().level == W::warning);
}

TEST_CASE("a diagonal too small, and one that blocks too much") {
    std::string small = std::string(cli_test::six_inch) + "[tube]\ndiagonal = 15 mm\n";
    CHECK(says(cl::check(project(small)), W::warning,
               "a 15 mm diagonal is smaller than the 22.4 mm cone"));
    std::string big = std::string(cli_test::six_inch) + "[tube]\ndiagonal = 50 mm\n";
    CHECK(says(cl::check(project(big)), W::warning, "the diagonal blocks 33% of the aperture"));
}

TEST_CASE("narrow edge zones and a slow sphere") {
    auto narrow =
        cl::check(project("[mirror]\ndiameter = 4 in\nfocal = 40 in\n[screen]\nzones = 12\n"));
    CHECK(says(narrow, W::warning, "the edge zone is 2.2 mm wide, too narrow to read"));
    CHECK(says(narrow, W::note, "a sphere is within a quarter wave"));
}

TEST_CASE("the check command") {
    auto fast = cli_test::scratch(
        "check.ini", "[mirror]\ndiameter = 12 in\nfocal ratio = 3.2\nthickness = 1 in\n");
    auto r = cli_test::run({"check", fast});
    CHECK(r.status == cl::cli::findings);
    CHECK(r.out.starts_with("warning: at f/3.2"));
    // a small mirror under a tall focuser needs a big diagonal; a low one keeps it small
    auto tall = cli_test::scratch(
        "check3.ini", "[mirror]\ndiameter = 4 in\nfocal = 40 in\n[screen]\nzones = 4\n");
    auto t = cli_test::run({"check", tall});
    CHECK(t.status == cl::cli::findings);
    CHECK(t.out.starts_with("warning: the diagonal blocks 31% of the aperture"));
    auto slow = cli_test::scratch("check2.ini",
                                  "[mirror]\ndiameter = 4 in\nfocal = 40 in\n[screen]\nzones = 4\n"
                                  "[tube]\nfocuser = 25 mm\nfield = 6 mm\n");
    auto s = cli_test::run({"check", slow});
    CHECK(s.status == cl::cli::ok);
    CHECK(s.out.starts_with("note: a sphere is within a quarter wave"));
    CHECK(cli_test::run({"check", slow, "--strict"}).status == cl::cli::findings);
}

TEST_CASE("the check as JSON") {
    auto fast = cli_test::scratch(
        "checkj.ini",
        "[mirror]\nname = Quick\ndiameter = 12 in\nfocal ratio = 3.2\nthickness = 1 in\n");
    auto r = cli_test::run({"check", fast, "--json"});
    CHECK(r.status == cl::cli::findings);
    CHECK(r.out.find(
              "\"mirror\": \"Quick\",\n  \"findings\": [\n    {\n      \"level\": \"warning\",") !=
          std::string::npos);
}
