#include "couderline/dew.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {

namespace {

constexpr double pi = 3.14159265358979323846;

struct Magnus {
    double b;
    double c;
};

// Sonntag's constants: over water, and over ice for the frost point
constexpr Magnus water{17.62, 243.12};
constexpr Magnus ice{22.46, 272.62};

void check_air(double air) {
    if (!(air > -60 && air < 50)) {
        throw DesignError("an air temperature from -60 C to 50 C");
    }
}

}  // namespace

double dew_point(double air, double rh) {
    check_air(air);
    if (!(rh > 0 && rh <= 100)) {
        throw DesignError("a relative humidity is more than 0% and at most 100%");
    }
    // a relative humidity is reckoned against water, even below freezing, so the vapour's
    // pressure comes from the water curve; it is then the ice curve's to say where frost forms
    double g = std::log(rh / 100) + water.b * air / (water.c + air);
    double dew = water.c * g / (water.b - g);
    if (dew >= 0) {
        return dew;
    }
    return ice.c * g / (ice.b - g);
}

double humidity(double air, double dew) {
    check_air(air);
    // below freezing a frost point may lie a little above the air, in air saturated over ice
    // but not yet over water; past saturation over water there is no such air
    const Magnus& m = dew < 0 ? ice : water;
    double rh = 100 * std::exp(m.b * dew / (m.c + dew) - water.b * air / (water.c + air));
    if (rh > 100 * (1 + 1e-9)) {
        throw DesignError("no air holds that much water: the dew point is above the air");
    }
    return rh;
}

double heater_watts(double area, double air, double dew, double margin, double chill) {
    if (!(area > 0) || margin < 0 || chill < 0) {
        throw DesignError("a heated area, a margin and a chill cannot be less than nothing");
    }
    double unheated = air - chill;
    double wanted = dew + margin;
    if (unheated >= wanted) {
        return 0;
    }
    // at the steady state the heater makes up what the surface loses above what it would lose
    // unheated: the loss goes with the surface's rise over its unheated temperature
    return surface_loss * area * 1e-6 * (wanted - unheated) / strip_coupling;
}

double diagonal_area(double minor) {
    if (!(minor > 0)) {
        throw DesignError("a diagonal's minor axis must be more than nothing");
    }
    // an ellipse of the minor axis by root two of it, both faces
    return 2 * pi * (minor / 2) * (minor * std::sqrt(2.0) / 2);
}

double lens_area(double diameter) {
    if (!(diameter > 0)) {
        throw DesignError("a lens must be more than nothing across");
    }
    return pi * diameter * diameter / 4;
}

}  // namespace cl
