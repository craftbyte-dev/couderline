#pragma once

#include "couderline/mirror.hpp"

namespace cl {

/// How the air takes heat off a mirror, watts a square metre a kelvin: still air, or a fan on the
/// back of the cell.
inline constexpr double still_air = 6;
inline constexpr double fan = 25;

/// How a mirror settles to the night air.
struct Cooling {
    /// The time constant, minutes: the time to close about two thirds of the gap to the air.
    double time_constant;
    /// The minutes to come within `within` kelvin of the air from `start` kelvin warmer.
    double minutes;
    /// How far the focus moves as the mirror cools by `start`, millimetres: the glass shrinks,
    /// and the radius of curvature with it.
    double focus_shift;
};

/// How long a mirror takes to cool. Conduction through glass a few centimetres thick is quick;
/// what sets the time is the air carrying the heat off its faces and edge, so the mirror is taken
/// as one body of its heat capacity losing heat at a rate `h` from its whole surface.
Cooling cooling(const Mirror& m, double start, double within = 0.5, double h = still_air);

}  // namespace cl
