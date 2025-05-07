#pragma once

#include <string>
#include <vector>

namespace cl {

/// A part of a telescope's tube and where its weight acts, millimetres up from the tube's bottom.
struct Part {
    std::string name;
    double kg;
    double at;
};

/// Where a tube balances, and what it weighs.
struct Balance {
    double kg;
    /// The centre of gravity, millimetres up from the tube's bottom: where the altitude bearings'
    /// centre should be for the tube to stay where it is pointed.
    double centre;
};

Balance balance(const std::vector<Part>& parts);

/// The weight to hang at `at` to bring the balance to `want`: positive to add, at a point on the
/// far side of `want` from the present centre. Throws DesignError when `at` is no lever at all.
double counterweight(const std::vector<Part>& parts, double want, double at);

/// The radius the altitude bearings need for their friction to hold the tube when an eyepiece
/// `extra` kilograms heavier goes in `lever` millimetres from them: the extra moment must not
/// beat the friction of the tube's whole weight on the pads, `friction` the coefficient between
/// the bearing and its pads, 0.1 for PTFE on textured laminate.
double bearing_radius(double tube_kg, double extra, double lever, double friction = 0.1);

/// How far an extra weight at a point moves the balance.
double shift(const std::vector<Part>& parts, double extra, double at);

}  // namespace cl
