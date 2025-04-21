#pragma once

#include <string>
#include <string_view>

namespace cl {

/// Which pair of conics a two mirror telescope is figured to. Each pair is free of spherical
/// aberration on the axis; they differ in which mirror is easy to make and test.
enum class Cassegrain {
    /// A paraboloid primary and a hyperboloid secondary.
    classical,
    /// An ellipsoid primary and a spherical secondary, the easiest pair to test.
    dall_kirkham,
    /// A spherical primary and an oblate ellipsoid secondary, its conic above nothing: the sphere
    /// leaves more aberration for the secondary to take out than a Dall-Kirkham's does.
    pressman_camichel
};

/// A kind by name: classical, dall-kirkham or pressman-camichel. Throws InputError.
Cassegrain cassegrain_kind(std::string_view name);

/// A two mirror telescope laid out from its primary and the focal length wanted. Lengths are
/// millimetres; the secondary is convex.
struct TwoMirror {
    /// The secondary's magnification: the system's focal length over the primary's.
    double magnification;
    /// The primary's vertex to the secondary's.
    double spacing;
    /// The secondary inside the primary's focus, and the secondary to the final focus.
    double inside;
    double to_focus;
    /// The secondary's radius of curvature.
    double secondary_curvature;
    /// The secondary's diameter, for the axial cone and a field `field` across at the focus.
    double secondary_diameter;
    double obstruction;
    /// The secondary's ray height over the primary's: how far down the cone it stands.
    double height_ratio;
    double primary_conic;
    double secondary_conic;
};

/// Lays out a two mirror telescope: a primary of diameter `D` and focal length `f1`, a system
/// focal length `F`, and the focus `back` millimetres behind the primary's vertex. The spacing
/// comes from the secondary imaging the primary's focus to the final focus; the conics from the
/// third order condition for no spherical aberration,
/// (K1 + 1) m^3 = k (m - 1)^3 (K2 + ((m + 1) / (m - 1))^2).
/// Throws DesignError for a layout that cannot be built.
TwoMirror cassegrain(double D, double f1, double F, double back, Cassegrain kind, double field = 0);

}  // namespace cl
