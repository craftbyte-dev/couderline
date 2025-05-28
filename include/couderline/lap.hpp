#pragma once

#include <string>
#include <vector>

#include "couderline/mirror.hpp"

namespace cl {

/// One square of pitch on the lap, by its centre, and the share of it inside the lap's edge.
struct Facet {
    double x;
    double y;
    double inside;
};

/// A pitch lap cast on the tool: a grid of square facets with channels between, set off from
/// the centre by a quarter of the grid both ways so that no channel runs through the centre and
/// the channels do not keep to the same zones. Millimetres.
struct Lap {
    double diameter;
    double facet;
    double channel;
    double offset;
    double thickness;
    std::vector<Facet> facets;
    /// The facets whole within the edge, and those cut by it and kept.
    int whole;
    int part;
    /// The area of pitch the mirror works on, square millimetres.
    double area;
    /// Grams of pitch in the facets.
    double grams;
};

/// The density of optical pitch, grams a cubic centimetre.
inline constexpr double pitch_density = 1.07;

/// A cut facet less than this share inside the edge is pared away.
inline constexpr double smallest_part = 0.25;

/// The lap for a mirror. A facet of 0 is chosen from the diameter, a seventh of it within 12 to
/// 40 mm; a channel of 0 is a sixth of the facet within 2 to 6 mm.
Lap lap(const Mirror& m, double facet = 0, double channel = 0, double thickness = 6);

/// The grade of Gugolz pitch for a room, Celsius: 55, 64 or 73, softer for a cold room.
int pitch_grade(double room);

/// The lap drawn at its size to print as a pattern for cutting the channels.
std::string lap_svg(const Lap& l);

}  // namespace cl
