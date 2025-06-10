#pragma once

#include <optional>
#include <string>
#include <vector>

#include "couderline/project.hpp"

namespace cl {

/// A mirror file found in a folder: the mirror it describes and what a check of it found, or
/// why it could not be read.
struct Entry {
    /// The path from the folder, with forward slashes whatever the system.
    std::string path;
    std::optional<Project> project;
    std::string error;
    int warnings = 0;
    int notes = 0;
};

/// Every mirror file, an .ini with a [mirror] section, under a folder and the folders in it, in
/// order of their paths. An .ini without a [mirror] section is not a mirror file and is passed
/// over; one that has one but cannot be read is listed with its error.
std::vector<Entry> library(const std::string& folder);

}  // namespace cl
