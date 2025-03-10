#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace cl {

/// A glass a mirror blank is made of, and what of it matters to the mirror maker.
struct Glass {
    std::string name;
    /// Density, grams a cubic centimetre.
    double density;
    /// Linear expansion, parts per million a kelvin.
    double expansion;
    /// Thermal diffusivity, square millimetres a second.
    double diffusivity;
    /// Young's modulus, gigapascals.
    double modulus;
    /// Poisson's ratio.
    double poisson;
    /// Specific heat, joules a gram a kelvin.
    double heat;
};

/// The glasses known, by name: plate, pyrex, bk7, quartz, zerodur, ...
const std::vector<Glass>& glasses();

/// A glass by name, ignoring case. Throws InputError naming the glasses known.
const Glass& glass(std::string_view name);

/// A telescope mirror: its size, its focal length, the conic its surface is figured to, and the
/// blank it is ground in. All lengths are millimetres.
struct Mirror {
    double diameter;
    double focal;
    /// The conic constant the figure aims at: 0 a sphere, -1 a paraboloid.
    double conic = -1;
    double thickness = 0;
    std::string glass = "pyrex";

    /// Throws DesignError for a mirror that cannot be: a focal length shorter than its diameter,
    /// or a thickness that is not positive when given.
    void check() const;

    double radius() const { return diameter / 2; }
    /// The radius of curvature at the centre: twice the focal length.
    double curvature() const { return 2 * focal; }
    double focal_ratio() const { return focal / diameter; }

    /// The depth of the surface at a radius from the centre, for this mirror's conic.
    double sag(double r) const;

    /// The depth of the centre below the edge for a sphere of this curvature: what grinding cuts.
    double sagitta() const;

    /// How far the figure departs, at a radius, from the sphere that touches it at the centre:
    /// what figuring has to take off. Negative where the glass is to be removed.
    double departure(double r) const;

    /// The greatest departure from the sphere that best fits over the whole mirror, which is the
    /// one figuring is done from, at its zone: about a quarter of the paraboloid's departure from
    /// the sphere at the centre's curvature.
    double best_sphere_departure() const;

    /// The thickness a blank of this diameter is usually given when none is: a sixth of it.
    double usual_thickness() const { return diameter / 6; }
    double blank_thickness() const { return thickness > 0 ? thickness : usual_thickness(); }

    /// Diameter over thickness: past 8 or so a mirror needs a careful cell.
    double aspect() const { return diameter / blank_thickness(); }

    /// The weight of the blank, kilograms, less the glass the curve takes out.
    double weight() const;
};

}  // namespace cl
