#pragma once

#include <vector>

#include "couderline/mirror.hpp"

namespace cl {

/// The flat diagonal of a Newtonian, sized for the cone of light it must turn out to the focuser.
struct Diagonal {
    /// The minor axis, millimetres: what a diagonal is sold by.
    double minor;
    /// The major axis of the ellipse, the minor times the square root of two at 45 degrees.
    double major() const;
    /// How far the diagonal's centre is set from the tube's axis, towards the primary and away
    /// from the focuser, so the cone it catches is centred on it.
    double offset;
    /// The field at the focus every point of which gets the whole of the primary's light.
    double field;
};

/// The minor axis that lights a field `field` millimetres across at the focus fully, the diagonal
/// standing `throw_` millimetres from the focus: the cone's width at the diagonal, f + (D - f)
/// L / F. Throws DesignError when the diagonal would be as big as the mirror or the throw is past
/// the focal length.
Diagonal size_diagonal(const Mirror& m, double throw_, double field = 0);

/// The field a diagonal of a given minor axis lights fully at that throw: the inverse.
double lit_field(const Mirror& m, double throw_, double minor);

/// The minor axes diagonals are usually sold in, millimetres.
const std::vector<double>& stock_diagonals();

/// The smallest stock diagonal that lights at least `field`, sized as size_diagonal, with the field
/// it really lights.
Diagonal stock_diagonal(const Mirror& m, double throw_, double field = 0);

/// The share of the mirror's diameter a diagonal blocks, and of its area.
double obstruction(const Mirror& m, const Diagonal& d);
double obstruction_area(const Mirror& m, const Diagonal& d);

}  // namespace cl
