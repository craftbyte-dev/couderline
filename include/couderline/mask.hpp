#pragma once

#include <string>
#include <vector>

#include "couderline/foucault.hpp"
#include "couderline/mirror.hpp"

namespace cl {

/// A Couder screen to print and cut out, as an SVG drawn in millimetres so that it prints at its
/// size: the mirror's outline, a pair of windows for each zone, one each side of the centre,
/// numbered, and a 100 mm bar to check the print against a ruler. `spread` is how far each window
/// reaches above and below the line through the centre, in degrees.
std::string mask_svg(const Mirror& m, const std::vector<foucault::Zone>& zones, double spread = 12,
                     const std::string& title = "");

/// The path of one window: the ring between two radii, `spread` degrees either side of the angle
/// `at`, in an SVG drawn with the mirror's centre at (cx, cy).
std::string window_path(double cx, double cy, double inner, double outer, double at, double spread);

}  // namespace cl
