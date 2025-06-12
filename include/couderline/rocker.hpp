#pragma once

#include <vector>

namespace cl {

/// Where an altitude bearing's pads sit either side of the bottom of the bearing, radians: at 35
/// degrees off the vertical, as on most Dobsonians. The pads press on the bearing with the
/// tube's weight over the cosine of this.
inline constexpr double pad_angle = 35 * 3.14159265358979323846 / 180;

/// The push at the eyepiece that moves the tube, newtons, at an altitude in degrees.
struct Motion {
    double altitude;
    double up;
    double round;
};

/// A Dobsonian's two motions. Lengths are millimetres, the torques newton metres.
struct Rocker {
    double altitude_torque;
    double azimuth_torque;
    /// The pads' radius on the ground board that makes the two motions feel the same at 45
    /// degrees, which is what makes a Dobsonian smooth to push.
    double matched_pads;
    std::vector<Motion> motions;
};

/// The motions of a tube of `tube_kg` on bearings of radius `bearing`, its eyepiece `lever`
/// from the bearings' centre, standing in a rocker box of `rocker_kg` on azimuth pads at radius
/// `pads`, with the friction of the bearings' pads and of the azimuth pads.
Rocker rocker(double tube_kg, double rocker_kg, double bearing, double lever, double pads,
              double altitude_friction = 0.1, double azimuth_friction = 0.1);

}  // namespace cl
