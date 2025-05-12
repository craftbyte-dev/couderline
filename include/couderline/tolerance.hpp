#pragma once

#include <string>
#include <vector>

#include "couderline/foucault.hpp"
#include "couderline/mirror.hpp"
#include "couderline/reduction.hpp"

namespace cl {

/// Rayleigh's quarter wave: a wavefront within a quarter wave peak to valley gives an image hard
/// to tell from a perfect one.
inline constexpr double rayleigh = 0.25;

/// Marechal's criterion: a wavefront within a fourteenth of a wave root mean square, which keeps
/// four fifths of the light in the central peak.
inline constexpr double marechal = 1.0 / 14;

/// The peak to valley wavefront, millimetres, that a conic `dk` away from the one wanted gives at
/// best focus. A sphere, one away from a paraboloid, gives D / (2048 F^3).
double conic_error(const Mirror& m, double dk);

/// How far from the wanted conic a mirror may be and still be within `waves` peak to valley at a
/// wavelength in nanometres.
double conic_tolerance(const Mirror& m, double waves = rayleigh, double wavelength = 550);

/// Whether the mirror would be good enough left a sphere: slow and small enough that a sphere is
/// within a quarter wave of the paraboloid.
bool sphere_will_do(const Mirror& m, double wavelength = 550);

/// The error a reading at a zone may have before that zone's light falls outside the Airy disc at
/// the focus, millimetres. A zone's error of focus tilts its rays across the focal plane by the
/// error times h / R, so the outer zones are held far tighter than the inner.
double zone_tolerance(const Mirror& m, double h, double wavelength = 550,
                      foucault::Source source = foucault::Source::moving);

/// What a reduction comes to: whether it meets each criterion, and the zones whose readings fall
/// outside their tolerance.
struct Verdict {
    bool rayleigh;
    bool marechal;
    /// The zones, numbered from 1, whose error is outside zone_tolerance.
    std::vector<int> zones_out;
    /// A line for a person: what to do next. Readings too scattered to fix the conic within its
    /// tolerance are sent back to be taken again before any glass is touched.
    std::string advice;
};

Verdict judge(const Mirror& m, const foucault::Reduction& r,
              foucault::Source source = foucault::Source::moving);

/// Whether readings look taken with the other source than the one they were reduced for: a
/// moving source's readings reduced as a fixed one's halve the conic, and a fixed source's
/// reduced as a moving one's double it. A conic within `slack` of twice or half the one wanted,
/// when that is far from the one wanted, is the sign. Empty when there is nothing to say.
std::string source_hint(const Mirror& m, const foucault::Reduction& r, foucault::Source source,
                        double slack = 0.06);

}  // namespace cl
