#pragma once

#include <string>
#include <vector>

#include "couderline/project.hpp"

namespace cl {

/// One thing about a design worth saying: a warning is worth changing before the glass is cut, a
/// note worth knowing.
struct Finding {
    enum class Level { warning, note };
    Level level;
    std::string what;
};

/// The zones a screen should have for a mirror: one for each 30 mm of diameter and never fewer
/// than four, and two more on a mirror faster than f/5, whose figure changes quickly towards the
/// edge.
int zones_wanted(const Mirror& m);

/// What a mirror maker would query in a design, warnings first.
std::vector<Finding> check(const Project& p);

}  // namespace cl
