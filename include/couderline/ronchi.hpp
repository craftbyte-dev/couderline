#pragma once

#include <string>
#include <vector>

#include "couderline/mirror.hpp"

namespace cl::ronchi {

/// A Ronchi grating with the source behind it, set `offset` millimetres from the centre's centre
/// of curvature: outside it when positive, inside when negative.
struct Grating {
    /// Lines an inch, as gratings are sold: 100 is usual.
    double lpi;
    double offset;

    /// The period of the grating, millimetres: one dark line and one clear.
    double period() const;
};

/// Where the light from a point (x, y) on the mirror crosses the grating, across the lines: the
/// grating's position less that zone's own focus, tilted out by the point's distance from the
/// centre over the radius of curvature.
double crossing(const Mirror& m, const Grating& g, double x, double y);

/// Whether the point (x, y) on the mirror is dark: its light falls on a line of the grating.
bool dark(const Mirror& m, const Grating& g, double x, double y);

/// The dark bands a sphere of this curvature would show across the whole mirror: what a grating
/// so far out gives a mirror maker to count.
double bands(const Mirror& m, const Grating& g);

/// The ronchigram as an SVG picture, `pixels` across: the mirror's disc with its dark bands, drawn
/// as runs of dark along each row.
std::string svg(const Mirror& m, const Grating& g, int pixels = 240);

/// The ronchigrams a grating shows at several offsets side by side, each `pixels` across and
/// labelled with its offset: inside and outside the centre of curvature, the bands bow opposite
/// ways, which is how a figure is read off the glass.
std::string strip_svg(const Mirror& m, double lpi, const std::vector<double>& offsets,
                      int pixels = 160);

}  // namespace cl::ronchi
