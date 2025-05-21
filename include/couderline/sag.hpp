#pragma once

#include <vector>

#include "couderline/mirror.hpp"

namespace cl {

/// The surface at one radius: how deep it is, how deep the sphere through its centre would be,
/// and what figuring takes off to get from either sphere to it. Lengths in millimetres.
struct SagPoint {
    double r;
    /// The depth of the figured surface below the plane touching its centre.
    double surface;
    /// The depth of the sphere of the centre's curvature.
    double sphere;
    /// The surface's departure from that sphere: positive where glass is to come off.
    double departure;
    /// The departure from the sphere that best fits the whole mirror, the one figured from.
    double from_best;
};

/// The radius of curvature of the sphere a mirror is best figured from: the one through its
/// centre and its edge, which halves the glass a paraboloid needs taken off.
double best_sphere_curvature(const Mirror& m);

/// The departure at a radius from the best fitting sphere. It is zero at the centre and the
/// edge, and for a paraboloid deepest at 0.707 of the edge.
double from_best_sphere(const Mirror& m, double r);

/// The surface at `steps` equal steps out from the centre to the edge, the centre included.
std::vector<SagPoint> sag_table(const Mirror& m, int steps);

}  // namespace cl
