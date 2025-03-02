#pragma once

#include "couderline/diagonal.hpp"
#include "couderline/mirror.hpp"

namespace cl {

/// What a Newtonian's tube is built around: the focuser, and the room the mirror and its cell
/// take. Lengths are millimetres.
struct TubeParts {
    /// The focuser's height above the tube's outside with its drawtube racked fully in.
    double focuser = 60;
    /// The travel left inside focus when the eyepiece is at focus, for eyepieces that focus
    /// further in and for a camera.
    double in_travel = 15;
    /// The tube wall's thickness.
    double wall = 3;
    /// The space from the mirror's face to the tube's bottom: the cell and the mirror's thickness.
    double cell = 50;
    /// The field to light fully at the focus.
    double field = 12;
};

/// A tube laid out for a mirror.
struct Tube {
    /// The tube's inside diameter: the mirror and room around it for the air to move.
    double inside;
    double outside;
    /// The diagonal's centre to the focus, the length the diagonal is sized for.
    double throw_;
    /// The mirror's face to the diagonal's centre along the axis.
    double mirror_to_diagonal;
    /// The diagonal's centre to the tube's front: as far as the tube's width, to shade the
    /// focuser from light that would come in past it.
    double front;
    /// The whole length of the tube.
    double length;
    Diagonal diagonal;
};

/// The room left round a mirror inside its tube: a tenth of its diameter, never less than 25 mm.
double clearance(double diameter);

/// Lays out a tube. Throws DesignError when the diagonal would stand past half the focal length,
/// as a tube on a very short mirror would ask.
Tube layout(const Mirror& m, const TubeParts& parts = {});

}  // namespace cl
