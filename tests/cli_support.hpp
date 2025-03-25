#pragma once

// What the command line tests share: running the program in memory, and writing the files its
// commands read.

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "couderline/cli.hpp"

namespace cli_test {

struct Result {
    int status;
    std::string out;
    std::string err;
};

/// Runs the program on the words given, with `input` on standard input.
inline Result run(std::vector<std::string> words, const std::string& input = "") {
    std::istringstream in(input);
    std::ostringstream out;
    std::ostringstream err;
    int status = cl::cli::run(words, in, out, err);
    return {status, out.str(), err.str()};
}

/// Writes a file into the temporary directory under a name unique to the test asking.
inline std::string scratch(const std::string& name, const std::string& content) {
    auto path = std::filesystem::temp_directory_path() / ("couderline-cli-" + name);
    std::ofstream(path, std::ios::binary) << content;
    return path.string();
}

/// A six inch f/8 paraboloid in pyrex, tested through five zones with a moving source.
inline const char* const six_inch =
    "[mirror]\nname = Garden six\ndiameter = 6 in\nfocal ratio = 8\nthickness = 1 in\n"
    "glass = pyrex\n[screen]\nzones = 5\n[tester]\nsource = moving\n";

}  // namespace cli_test
