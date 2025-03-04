#pragma once

#include <vector>

#include "couderline/mirror.hpp"

namespace cl {

/// An eyepiece: its focal length, the field it shows the eye, and its field stop when known.
struct Eyepiece {
    double focal;
    /// The apparent field, degrees.
    double apparent = 50;
    /// The field stop's diameter, millimetres, or 0 when not given.
    double field_stop = 0;
    /// A Barlow's power, 1 for none.
    double barlow = 1;
};

/// What an eyepiece does on a telescope.
struct View {
    double magnification;
    /// The exit pupil, millimetres: the beam the eye receives.
    double exit_pupil;
    /// The true field of the sky, degrees: from the field stop when it is given, which is exact,
    /// or else the apparent field over the magnification.
    double true_field;
};

View view(const Mirror& m, const Eyepiece& e);

/// The lowest power worth using: an exit pupil as wide as a dark adapted eye, `pupil` millimetres.
double lowest_power(const Mirror& m, double pupil = 7);

/// The highest power worth using on a steady night: twice the aperture in millimetres.
double highest_power(const Mirror& m);

/// The eyepiece focal lengths that give the exit pupils a set is usually chosen by: a low power
/// at the eye's pupil, then 4, 2, 1 and 0.5 millimetres, each rounded to a focal length sold.
std::vector<double> suggested_set(const Mirror& m, double pupil = 7);

}  // namespace cl
