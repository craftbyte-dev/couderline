#include <fstream>
#include <regex>
#include <set>
#include <sstream>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"
#include "couderline/project.hpp"
#include "couderline/readings.hpp"
#include "couderline/version.hpp"

namespace {

std::string source_file(const std::string& name) {
    std::ifstream in(std::string(COUDERLINE_EXAMPLES) + "/../" + name, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

std::string readme() {
    return source_file("README.md");
}

/// The first block fenced as `fence`, without its fences.
std::string block(const std::string& text, const std::string& fence) {
    auto at = text.find("```" + fence + "\n");
    REQUIRE(at != std::string::npos);
    at += 4 + fence.size();
    return text.substr(at, text.find("```", at) - at);
}

}  // namespace

TEST_CASE("the README's mirror file reads") {
    cl::Project p = cl::parse_project(block(readme(), "ini"));
    CHECK(p.name == "Garden six");
    CHECK(p.zones.size() == 6);
    CHECK(p.diagonal.has_value());
}

TEST_CASE("the README's readings sheet reads") {
    std::string text = readme();
    auto at = text.find("```\nzone,");
    REQUIRE(at != std::string::npos);
    std::string sheet = text.substr(at + 4, text.find("```", at + 4) - at - 4);
    auto nights = cl::foucault::parse_readings(sheet, 6);
    CHECK(nights.size() == 2);
    CHECK(nights[1].label == "2025-04-20");
    CHECK(nights[0].count.front() == 2);
}

TEST_CASE("the README's commands are the program's") {
    std::string text = readme();
    std::set<std::string> listed;
    std::regex row("\\n\\| `([a-z]+)` \\|");
    for (auto it = std::sregex_iterator(text.begin(), text.end(), row);
         it != std::sregex_iterator(); ++it) {
        listed.insert((*it)[1]);
    }
    std::set<std::string> have;
    std::istringstream help(cli_test::run({"help"}).out);
    std::string line;
    while (std::getline(help, line)) {
        if (line.starts_with("  ")) {
            have.insert(line.substr(2, line.find(' ', 2) - 2));
        }
    }
    CHECK(listed == have);
}

TEST_CASE("every example the README shows is what the program prints") {
    std::string text = readme();
    const std::string fence = "```\n$ couderline ";
    int shown = 0;
    for (auto at = text.find(fence); at != std::string::npos; at = text.find(fence, at + 1)) {
        auto start = at + 4;
        auto end = text.find("```", start);
        std::string body = text.substr(start, end - start);
        std::string command = body.substr(2, body.find('\n') - 2);
        std::string want = body.substr(body.find('\n') + 1);
        std::istringstream words(command.substr(std::string("couderline ").size()));
        std::vector<std::string> args;
        for (std::string w; words >> w;) {
            // a path into the examples, as the reader at the top of the source tree has it
            if (w.starts_with("examples/")) {
                w = std::string(COUDERLINE_EXAMPLES) + w.substr(std::string("examples").size());
            }
            args.push_back(w);
        }
        INFO(command);
        CHECK(cli_test::run(args).out == want);
        ++shown;
    }
    // the reduction at the top, and the comparison further down
    CHECK(shown >= 2);
}

TEST_CASE("every command the README quotes runs") {
    std::string text = readme();
    std::regex quoted("`couderline ([^`]+)`");
    int ran = 0;
    for (auto it = std::sregex_iterator(text.begin(), text.end(), quoted);
         it != std::sregex_iterator(); ++it) {
        std::istringstream words((*it)[1]);
        std::vector<std::string> args;
        for (std::string w; words >> w;) {
            // the README names the example's file as a reader would have it
            if (w == "mirror.ini") {
                w = std::string(COUDERLINE_EXAMPLES) + "/garden-six/mirror.ini";
            }
            // a placeholder for any command
            if (w == "COMMAND") {
                w = "zones";
            }
            args.push_back(w);
        }
        INFO((*it)[1]);
        CHECK(cli_test::run(args).status == cl::cli::ok);
        ++ran;
    }
    // the quoted commands were found, so the check above means something
    CHECK(ran >= 3);
}

TEST_CASE("the changelog's latest release is the program's version") {
    std::string log = source_file("CHANGELOG.md");
    std::smatch m;
    REQUIRE(
        std::regex_search(log, m, std::regex(R"(\n## (\d+\.\d+\.\d+), (\d{4}-\d{2}-\d{2})\n)")));
    CHECK(m[1].str() == cl::version);
    // and every command the changelog names in backquotes is one the program has
    std::regex named("- `([a-z]+)`:");
    for (auto it = std::sregex_iterator(log.begin(), log.end(), named);
         it != std::sregex_iterator(); ++it) {
        std::string command = (*it)[1].str();
        INFO(command);
        CHECK(cli_test::run({command, "--help"}).status == cl::cli::ok);
    }
}
