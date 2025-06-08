#pragma once

#include <optional>

#include "couderline/foucault.hpp"
#include "couderline/mirror.hpp"

namespace cl {

/// Astigmatism found at the centre of curvature: the knife nulls one diameter of the mirror at
/// a different place from the diameter across it. Lengths in millimetres.
struct Astigmatism {
    /// The difference of the radii of curvature of the two diameters.
    double difference;
    /// The wavefront it puts in, peak to valley and rms, at best focus.
    double pv;
    double rms;
    /// The share of it the mirror itself carries, and the share the stand or the tester does,
    /// when it was read again with the mirror turned a quarter turn.
    std::optional<double> mirror;
    std::optional<double> stand;
};

/// The astigmatism from the difference in the null between the two diameters, read with a
/// source moving with the knife, or a fixed one, which doubles the difference. A second
/// difference read with the mirror turned a quarter turn on its stand splits the mirror's share
/// from the stand's: the mirror's turns with it and changes sign, the stand's stays.
Astigmatism astigmatism(const Mirror& m, double difference, foucault::Source source,
                        std::optional<double> turned = std::nullopt);

/// The wavefront, peak to valley, of astigmatism between two radii that differ by `dr`:
/// D^2 dR / (4 R^2).
double astigmatism_pv(const Mirror& m, double dr);

/// The difference in radius that puts a quarter wave of astigmatism on the wavefront.
double astigmatism_tolerance(const Mirror& m, double wavelength = 550);

}  // namespace cl
