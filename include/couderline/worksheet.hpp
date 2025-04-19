#pragma once

#include <string>

#include "couderline/project.hpp"

namespace cl {

/// A night's test sheet in Markdown, to print and take to the tester: the mirror and how the
/// tester is set, then each zone with the reading a perfect mirror gives, its tolerance, and a
/// box for each of `readings` readings.
std::string worksheet(const Project& p, int readings = 3, const std::string& night = "");

/// The same as a readings sheet with the readings left out, to type the night's figures into and
/// hand to reduce.
std::string blank_readings(const Project& p, int readings = 3, const std::string& night = "");

}  // namespace cl
