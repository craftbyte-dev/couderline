#include "couderline/library.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

#include "couderline/check.hpp"
#include "couderline/error.hpp"
#include "couderline/text.hpp"

namespace cl {

namespace fs = std::filesystem;

namespace {

bool has_mirror_section(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    std::string line;
    while (std::getline(in, line)) {
        std::string t = text::lower(text::trim(line));
        if (t == "[mirror]") {
            return true;
        }
    }
    return false;
}

}  // namespace

std::vector<Entry> library(const std::string& folder) {
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) {
        throw InputError("not a folder", 0, folder);
    }
    std::vector<fs::path> files;
    for (fs::recursive_directory_iterator it(folder, ec), end; it != end && !ec; it.increment(ec)) {
        if (it->is_regular_file(ec) && text::lower(it->path().extension().string()) == ".ini") {
            files.push_back(it->path());
        }
    }
    if (ec) {
        throw InputError("cannot read the folder: " + ec.message(), 0, folder);
    }
    std::vector<Entry> entries;
    for (const fs::path& f : files) {
        if (!has_mirror_section(f)) {
            continue;
        }
        Entry e;
        e.path = fs::relative(f, folder).generic_string();
        try {
            Project p = read_project(f.string());
            for (const Finding& found : check(p)) {
                if (found.level == Finding::Level::warning) {
                    ++e.warnings;
                } else {
                    ++e.notes;
                }
            }
            e.project = std::move(p);
        } catch (const InputError& err) {
            e.error = err.line() > 0 ? "line " + std::to_string(err.line()) + ": " + err.detail()
                                     : err.detail();
        } catch (const DesignError& err) {
            e.error = err.what();
        }
        entries.push_back(std::move(e));
    }
    std::sort(entries.begin(), entries.end(),
              [](const Entry& a, const Entry& b) { return a.path < b.path; });
    return entries;
}

}  // namespace cl
