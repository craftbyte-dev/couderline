#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "couderline/foucault.hpp"
#include "couderline/mirror.hpp"
#include "couderline/tube.hpp"

namespace cl {

/// Everything a mirror file says: the mirror, the screen it is tested through, how the tester is
/// set up, and the tube it is going into.
struct Project {
    std::string name;
    Mirror mirror;
    /// What the mirror is for: a Newtonian's primary, with a diagonal and a tube to lay out, or a
    /// Cassegrain's, whose secondary is laid out by the cassegrain command instead.
    enum class Telescope { newtonian, cassegrain };
    Telescope telescope = Telescope::newtonian;
    std::vector<foucault::Zone> zones;
    foucault::Source source = foucault::Source::moving;
    /// The wavelength errors are counted in, nanometres.
    double wavelength = 550;
    TubeParts tube;
    /// The diagonal chosen, when the file names one, its minor axis in millimetres.
    std::optional<double> diagonal;
};

/// Reads a mirror file's text. [mirror] gives the diameter and the focal length or focal ratio,
/// and may give the conic, the thickness, the glass and a name; [screen] the number of zones and
/// a centre hole, or the zones' edges outright; [tester] the source and the wavelength; [tube] the
/// focuser, the travel, the wall, the cell, the field and a diagonal. Only [mirror] is needed. An
/// InputError names the line of the value it could not take.
Project parse_project(std::string_view text);

/// Reads a mirror file from disk, naming it in any error.
Project read_project(const std::string& path);

/// Reads a file's text, an InputError naming it if it cannot be read.
std::string read_file(const std::string& path);

}  // namespace cl
