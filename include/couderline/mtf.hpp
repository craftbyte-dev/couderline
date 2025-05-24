#pragma once

#include <vector>

namespace cl {

/// The area two circles of radii `a` and `b` share when their centres are `d` apart.
double circle_overlap(double a, double b, double d);

/// The contrast an aperture of unit radius with a central obstruction passes at a spatial
/// frequency, given as a fraction of the cutoff D/lambda: the overlap of the pupil with itself
/// shifted by twice the fraction, over the pupil's area. 1 at nothing, 0 at the cutoff.
double mtf(double frequency, double obstruction);

/// Shannon's rule of thumb for what a wavefront error, rms in waves, takes off the contrast at a
/// frequency: most at half the cutoff, nothing at either end. Good to about a fifteenth of a wave
/// rms; past a fifth of a wave it is not to be trusted.
double aberration_factor(double frequency, double rms);

struct MtfPoint {
    /// The fraction of the cutoff.
    double frequency;
    /// Cycles an arcsecond on the sky.
    double per_arcsecond;
    double clear;
    double obstructed;
    /// With the wavefront error as well.
    double figured;
};

/// The curve at `steps` equal steps from nothing to the cutoff, for an aperture in millimetres
/// and a wavelength in nanometres.
std::vector<MtfPoint> mtf_curve(double aperture, double wavelength, double obstruction, double rms,
                                int steps);

}  // namespace cl
