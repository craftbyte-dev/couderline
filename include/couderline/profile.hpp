#pragma once

#include <string>
#include <vector>

#include "couderline/reduction.hpp"

namespace cl::foucault {

/// The zones, numbered from 1, that stand high by more than `limit` millimetres: where the next
/// strokes should go to bring the surface down to the figure.
std::vector<int> high_zones(const Reduction& r, double limit);

/// The surface error across the mirror as an SVG chart, `width` by `height` pixels: the error at
/// each zone in nanometres from the centre to the edge, against the eighth wave either way that
/// Rayleigh's quarter wave allows the surface.
std::string profile_svg(const Reduction& r, double radius, int width = 480, int height = 240);

/// The profile as CSV for a spreadsheet or a plotting program: a row for each zone with its
/// middle in millimetres, the reading measured and the one wanted, the surface in nanometres and
/// the wavefront in waves at `wavelength` nanometres, and whether it stands high by `limit`.
std::string profile_csv(const Reduction& r, double wavelength, double limit);

}  // namespace cl::foucault
