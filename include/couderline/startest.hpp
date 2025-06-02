#pragma once

#include <string>

#include "couderline/mirror.hpp"

namespace cl {

/// How to star test a mirror: how far to rack the focuser either side of focus to put a number
/// of waves of defocus on the wavefront, and what is seen there.
struct StarTest {
    double waves;
    /// The rack either side of focus, millimetres: 8 N lambda F squared.
    double rack;
    /// The out of focus disc at the focal plane, millimetres across.
    double disc;
    /// The bright rings across the disc: about one for each wave of defocus.
    int rings;
    /// The eyepiece that gives a millimetre exit pupil, which shows the rings well.
    double eyepiece;
    double power;
};

/// The star test of a mirror at a wavelength in nanometres with `waves` of defocus, 4 to 12 the
/// usual range.
StarTest star_test(const Mirror& m, double waves = 8, double wavelength = 550);

/// How a mirror figured to `measured` instead of its conic looks either side of focus. Empty
/// when the two sides should look the same within a quarter wave.
std::string spherical_signature(const Mirror& m, double measured, double wavelength = 550);

}  // namespace cl
