#pragma once

#include "couderline/mirror.hpp"

namespace cl {

/// The field a paraboloid images well. Lengths are millimetres at the focus; angles are minutes
/// of arc on the sky.
struct Field {
    /// The diameter at the focus within which coma's blur is smaller than the Airy disc. Coma's
    /// tangential length at an angle theta off the axis is 3 theta f / 16 F^2; setting it to the
    /// Airy disc's diameter, 2.44 wavelengths times F, the field grows as the cube of the focal
    /// ratio. Other criteria give other constants; this one asks that a star look like a star.
    double coma_free;
    double coma_free_arcmin;
    /// How far the focus may be off and the image still be sharp: plus or minus 2 wavelengths F^2.
    double depth_of_focus;
    /// The diameter within which the focal surface, curved with the focal length's radius, stays
    /// within the depth of focus of a flat camera sensor.
    double flat;
};

Field field(const Mirror& m, double wavelength = 550);

/// How long coma draws a star at a distance `r` from the centre of the field, millimetres.
double coma_length(const Mirror& m, double r);

}  // namespace cl
