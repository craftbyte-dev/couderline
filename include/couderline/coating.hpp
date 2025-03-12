#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "couderline/mirror.hpp"

namespace cl {

/// A mirror's reflecting coat and what it does.
struct Coating {
    std::string name;
    /// The share of visual light it reflects when new.
    double reflect;
    /// What it loses a year in the open air of an observatory or a garage.
    double loss_a_year;
};

/// The coats known: aluminium with a protective overcoat, enhanced aluminium, silver, and bare
/// glass for testing.
const std::vector<Coating>& coatings();

/// A coat by name, ignoring case. Throws InputError naming the coats known.
const Coating& coating(std::string_view name);

/// The share of the light a Newtonian brings to the eye: both mirrors' coats, the light the
/// diagonal blocks, and the eyepiece's own transmission.
double throughput(const Coating& primary, const Coating& diagonal, double obstruction,
                  double eyepiece = 0.95);

/// The magnitudes a throughput costs against a perfect telescope.
double magnitude_loss(double throughput);

/// The years before a coat falls to a share of what it reflected new, as aluminium does: when it
/// is worth sending the mirror to be recoated.
double years_until(const Coating& c, double share = 0.9);

/// How far off the eyepiece's axis the primary's may point and the stars at the centre stay free
/// of coma: the radius of the coma free field, millimetres at the focus.
double collimation_tolerance(const Mirror& m, double wavelength = 550);

}  // namespace cl
