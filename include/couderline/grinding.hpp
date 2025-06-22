#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "couderline/mirror.hpp"

namespace cl {

/// An abrasive, by the name it is sold under, and the size of its grains.
struct Grit {
    std::string name;
    /// The grains' size, microns.
    double microns;
};

/// The grits of a usual kit, coarsest first: carborundum for hogging, then aluminium oxide.
const std::vector<Grit>& grits();

/// A grit by its name, such as "80" or "#80" or "9um". Throws InputError naming those known.
const Grit& grit(std::string_view name);

/// One stage of grinding: a grit, the glass it must take off, and the wet sets that takes.
struct Stage {
    Grit grit;
    /// What the stage takes off at the centre, millimetres.
    double depth;
    /// Wet sets of about five minutes, rounded up.
    int wets;
    /// What to look for before going on to the next grit.
    std::string done_when;
};

/// The glass a wet set of a grit takes off a mirror, millimetres: it goes with the square root of
/// the grains' size and falls as the area to be worked grows. A rule of thumb from mirror makers'
/// logs, for a full size tool and a third diameter stroke.
double rate(const Grit& g, double diameter);

/// The schedule to grind a mirror from where it is, its sagitta now `cut` millimetres, to the end
/// of the finest grit. Hogging starts with the coarsest grit a mirror needs: #60 for a deep curve,
/// #80 for most, #120 when little is left. Each grit after it takes off three times the pits of
/// the one before.
std::vector<Stage> schedule(const Mirror& m, double cut = 0);

/// The wet sets of a whole schedule.
int total_wets(const std::vector<Stage>& stages);

/// The grit a wet takes, grams: about half a teaspoon, 2.5 g, on a six inch and a teaspoon on a
/// twelve, so in proportion to the diameter; a bigger mirror's grit is spread thinner.
double grit_per_wet(double diameter);

/// The grams of grit to have for a stage, rounded up to the next 5 g, with a fifth over for wets
/// that go wrong.
double grit_for(const Stage& s, double diameter);

/// The glass the mirror loses in a stage, grams. Hogging takes out the curve, the cap between a
/// sagitta of `cut` and the one wanted; every stage after it takes a layer of its depth off the
/// whole face.
double glass_for(const Mirror& m, const Stage& s, bool hogging, double cut = 0);

}  // namespace cl
