#include "couderline/rocker.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {

namespace {
constexpr double g = 9.80665;
constexpr double degree = 3.14159265358979323846 / 180;
}  // namespace

Rocker rocker(double tube_kg, double rocker_kg, double bearing, double lever, double pads,
              double altitude_friction, double azimuth_friction) {
    if (!(tube_kg > 0) || rocker_kg < 0) {
        throw DesignError("a tube weighs something, and a rocker box nothing or more");
    }
    if (!(bearing > 0) || !(lever > 0) || !(pads > 0)) {
        throw DesignError("bearings, pads and the eyepiece's lever must be more than nothing");
    }
    if (!(altitude_friction > 0 && altitude_friction < 1) ||
        !(azimuth_friction > 0 && azimuth_friction < 1)) {
        throw DesignError("a friction between plastic pads and a bearing is between 0 and 1");
    }
    Rocker r{};
    // the pads either side push in along the bearing's radius, so their reactions add to more
    // than the weight: W / cos of the pad angle in all
    double pressed = tube_kg * g / std::cos(pad_angle);
    r.altitude_torque = altitude_friction * pressed * bearing / 1000;
    // the azimuth pads carry the tube and the rocker box both
    double weight = (tube_kg + rocker_kg) * g;
    r.azimuth_torque = azimuth_friction * weight * pads / 1000;
    r.matched_pads = r.altitude_torque * std::cos(45 * degree) / (azimuth_friction * weight) * 1000;
    for (double a : {15.0, 30.0, 45.0, 60.0, 75.0, 85.0}) {
        // pushed round, the eyepiece swings on the azimuth axis at its horizontal distance,
        // which shrinks as the tube rises
        double arm = lever / 1000 * std::cos(a * degree);
        r.motions.push_back({a, r.altitude_torque / (lever / 1000), r.azimuth_torque / arm});
    }
    return r;
}

}  // namespace cl
