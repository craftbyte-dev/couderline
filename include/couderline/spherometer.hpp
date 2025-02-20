#pragma once

namespace cl {

/// A spherometer: three feet on a circle, or two at the ends of a bar, and a gauge between them.
/// Its reading is how far the gauge's tip stands above or below the plane of the feet.
struct Spherometer {
    /// The distance from the gauge to each foot, millimetres: the circle's radius for three feet,
    /// half the bar for two.
    double span;
    /// The radius of a ball foot, 0 for a knife edge or a point.
    double ball = 0;

    /// Throws DesignError for a span or a ball that cannot be.
    void check() const;

    /// The radius of curvature from a reading on a concave surface, the gauge sunk below its feet
    /// by `depth` millimetres. Ball feet touch a concave surface inside the circle of their
    /// centres, so the ball's radius is added back.
    double concave(double depth) const;

    /// The same on a convex surface, as the tool is: the ball's radius taken off.
    double convex(double depth) const;

    /// The reading a concave surface of a radius gives: the inverse of concave().
    double reading(double curvature) const;

    /// How far off a radius from one reading is when the gauge is read to within `resolution`:
    /// the change of radius for a change of the reading, which grows as the curve flattens.
    double uncertainty(double depth, double resolution) const;
};

}  // namespace cl
