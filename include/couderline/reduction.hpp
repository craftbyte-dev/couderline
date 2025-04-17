#pragma once

#include <vector>

#include "couderline/foucault.hpp"
#include "couderline/mirror.hpp"

namespace cl::foucault {

/// What a set of Foucault readings says about a mirror, zone by zone and as a whole.
struct Reduction {
    std::vector<Zone> zones;
    /// The readings as taken, from the first zone's, millimetres.
    std::vector<double> measured;
    /// What a perfect mirror of the conic wanted would read.
    std::vector<double> ideal;
    /// Measured less ideal: positive where a zone's centre of curvature lies too far out.
    std::vector<double> error;
    /// The surface's height above the wanted figure at each zone, after the best refocus,
    /// millimetres: positive is glass still to come off.
    std::vector<double> surface;
    /// The conic the readings best fit, whatever was wanted.
    double conic;
    /// The standard error of that conic, from how far the readings scatter about the fit: nothing
    /// for readings that lie on it, and large when a night's readings wander.
    double conic_error;
    /// Peak to valley and root mean square of the wavefront, in waves of the wavelength given.
    double pv;
    double rms;
    /// The share of a perfect mirror's light in the central peak, by Marechal's rule.
    double strehl;
    /// The wavelength the waves are counted in, nanometres.
    double wavelength;
};

/// Reduces readings taken through a screen's zones, from the first zone's, with the light as
/// given. The wavefront errors are worked out the classical way: each zone's error of focus is a
/// tilt of the surface there, the tilts summed out from the centre give the surface, and the best
/// refocus, a term in h^2 fitted over the zones' areas, is taken off. Throws InputError when the
/// readings are not one to a zone.
Reduction reduce(const Mirror& m, const std::vector<Zone>& zones,
                 const std::vector<double>& measured, Source source = Source::moving,
                 double wavelength = 550);

}  // namespace cl::foucault
