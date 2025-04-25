#pragma once

#include <string>

#include "couderline/project.hpp"

namespace cl {

/// The whole of a mirror's making and the telescope around it, as a Markdown report: the mirror,
/// the grinding, the screen and its tolerances, the tube and diagonal, the cell, cooling, the
/// eyepieces and what it will show. Every figure comes from the same calculations the commands
/// print, so the report and the commands agree.
std::string report(const Project& p);

}  // namespace cl
