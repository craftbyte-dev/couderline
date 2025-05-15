#pragma once

#include <string>

#include "couderline/mirror.hpp"
#include "couderline/tube.hpp"

namespace cl {

/// A Newtonian seen from the side, drawn to scale in millimetres: the tube, the mirror on its
/// cell at the bottom, the diagonal at 45 degrees, the cone of light from the mirror's edge to the
/// focus out past the tube's side, and the focuser. The drawing's width is the tube's length.
std::string side_view_svg(const Mirror& m, const Tube& t, const TubeParts& parts);

}  // namespace cl
