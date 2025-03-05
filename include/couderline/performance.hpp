#pragma once

#include "couderline/mirror.hpp"

namespace cl {

/// What an aperture can do on the sky, with a central obstruction `obstruction` of its diameter.
/// Angles are seconds of arc, lengths millimetres, wavelengths nanometres.
struct Performance {
    /// Dawes's limit for two equal stars, 116 over the aperture in millimetres.
    double dawes;
    /// Rayleigh's, the first dark ring of the Airy pattern: 1.22 wavelengths over the aperture.
    double rayleigh;
    /// Sparrow's, where the dip between two stars just vanishes: 0.947 wavelengths over the
    /// aperture.
    double sparrow;
    /// The light gathered against a dark adapted eye's 7 mm pupil.
    double light_grasp;
    /// The faintest star a practised eye sees on a dark night.
    double limiting_magnitude;
    /// The Airy disc's radius at the focus, to its first dark ring.
    double airy_radius;
    /// The central peak's brightness against an unobstructed aperture of the same size.
    double peak;
    /// The aperture an unobstructed telescope would need for the same contrast on planetary
    /// detail, by the usual rule of the aperture less the obstruction.
    double contrast_aperture;
};

Performance performance(const Mirror& m, double obstruction = 0, double wavelength = 550);

}  // namespace cl
