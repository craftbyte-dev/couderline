#pragma once

#include "couderline/mirror.hpp"

namespace cl {

/// A radius of curvature found on the bench, with how far either way it may be out.
/// Millimetres.
struct Measured {
    double curvature;
    double uncertainty;

    double focal() const { return curvature / 2; }
};

/// The sun's mean angular diameter, radians. Over the year it is this, 1.7% either way.
inline constexpr double sun_diameter = 0.009305;
inline constexpr double sun_spread = 0.0167;

/// The tape from the mirror's face to the knife at the null of a source moving with it: that is
/// the radius of curvature, read to `to` millimetres.
Measured from_tape(double distance, double to);

/// A source and the sharp image of it the mirror forms, each measured from the face: the focal
/// length by the lens equation, 1/f = 1/u + 1/v. Each distance read to `to` millimetres.
Measured from_conjugates(double source, double image, double to);

/// The diameter of the sun's image at the focus: the focal length is that over the sun's angular
/// size, which itself varies through the year.
Measured from_sun(double image, double to);

/// How much deeper the curve must be ground to reach the mirror's radius, in sagitta at the edge.
/// Negative where it is already deeper than wanted.
double sagitta_to_go(const Mirror& m, double curvature);

}  // namespace cl
