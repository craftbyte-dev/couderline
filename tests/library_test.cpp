#include "couderline/library.hpp"

#include <filesystem>
#include <fstream>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"
#include "couderline/error.hpp"

namespace fs = std::filesystem;

namespace {

// a folder of mirror files, made fresh for each test that asks
fs::path shelf(const std::string& name) {
    fs::path dir = fs::temp_directory_path() / ("couderline-library-" + name);
    fs::remove_all(dir);
    fs::create_directories(dir / "old");
    std::ofstream(dir / "six.ini", std::ios::binary) << cli_test::six_inch;
    std::ofstream(dir / "old" / "fast.ini", std::ios::binary)
        << "[mirror]\nname = Quick\ndiameter = 12 in\nfocal ratio = 3.2\nthickness = 1 in\n";
    std::ofstream(dir / "old" / "broken.ini", std::ios::binary)
        << "[mirror]\ndiameter = 6 furlongs\nfocal ratio = 8\n";
    std::ofstream(dir / "settings.ini", std::ios::binary) << "[printer]\nscale = 1\n";
    std::ofstream(dir / "notes.txt", std::ios::binary) << "[mirror]\n";
    return dir;
}

}  // namespace

TEST_CASE("a folder's mirror files in order of their paths") {
    auto dir = shelf("order");
    auto found = cl::library(dir.string());
    REQUIRE(found.size() == 3);
    CHECK(found[0].path == "old/broken.ini");
    CHECK(found[1].path == "old/fast.ini");
    CHECK(found[2].path == "six.ini");
}

TEST_CASE("each mirror is read and checked") {
    auto found = cl::library(shelf("checked").string());
    const auto& fast = found[1];
    REQUIRE(fast.project);
    CHECK(fast.project->name == "Quick");
    CHECK(fast.warnings > 0);
    const auto& six = found[2];
    REQUIRE(six.project);
    CHECK(six.project->mirror.diameter == Catch::Approx(152.4));
    CHECK(six.error.empty());
}

TEST_CASE("a mirror file that cannot be read is listed with why") {
    auto found = cl::library(shelf("broken").string());
    const auto& broken = found[0];
    CHECK_FALSE(broken.project);
    CHECK(broken.error.rfind("line 2: ", 0) == 0);
    CHECK(broken.error.find("furlongs") != std::string::npos);
}

TEST_CASE("a folder that is not there") {
    CHECK_THROWS_AS(cl::library((fs::temp_directory_path() / "couderline-no-such-shelf").string()),
                    cl::InputError);
}

TEST_CASE("the library command lists the folder") {
    auto dir = shelf("command");
    auto r = cli_test::run({"library", dir.string()});
    CHECK(r.status == cl::cli::findings);
    CHECK(r.out.find("file            mirror     f/  conic  glass  checked\n") !=
          std::string::npos);
    CHECK(r.out.find("old/broken.ini                               cannot be read\n") !=
          std::string::npos);
    CHECK(r.out.find("six.ini         152.4 mm  8.0  -1.00  pyrex  2 notes\n") !=
          std::string::npos);
    CHECK(r.out.find("old/broken.ini: line 2: ") != std::string::npos);
}

TEST_CASE("the library as JSON, and an empty folder") {
    auto dir = shelf("json");
    auto r = cli_test::run({"library", dir.string(), "--json"});
    CHECK(r.out.find("\"path\": \"old/fast.ini\",\n      \"name\": \"Quick\",") !=
          std::string::npos);
    CHECK(r.out.find("\"warnings\": ") != std::string::npos);
    auto empty = fs::temp_directory_path() / "couderline-library-empty";
    fs::remove_all(empty);
    fs::create_directories(empty);
    auto none = cli_test::run({"library", empty.string()});
    CHECK(none.status == cl::cli::ok);
    CHECK(none.out == "no mirror files in " + empty.string() + "\n");
    CHECK(cli_test::run({"library"}).status == cl::cli::usage);
}
