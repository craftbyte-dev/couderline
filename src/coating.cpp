#include "couderline/coating.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>

#include "couderline/error.hpp"
#include "couderline/field.hpp"

namespace cl {

const std::vector<Coating>& coatings() {
    static const std::vector<Coating> all = {
        {"aluminium", 0.88, 0.015},
        {"enhanced", 0.95, 0.01},
        {"silver", 0.975, 0.03},
        {"bare", 0.04, 0},
    };
    return all;
}

const Coating& coating(std::string_view name) {
    std::string want(name);
    std::transform(want.begin(), want.end(), want.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (want == "aluminum" || want == "protected aluminium") {
        want = "aluminium";
    }
    for (const Coating& c : coatings()) {
        if (c.name == want) {
            return c;
        }
    }
    std::string known;
    for (const Coating& c : coatings()) {
        known += (known.empty() ? "" : ", ") + c.name;
    }
    throw InputError("no coating \"" + std::string(name) + "\"; there are " + known);
}

double throughput(const Coating& primary, const Coating& diagonal, double obstruction,
                  double eyepiece) {
    if (!(obstruction >= 0 && obstruction < 1) || !(eyepiece > 0 && eyepiece <= 1)) {
        throw DesignError(
            "an obstruction is a share of the aperture and an eyepiece passes "
            "some of the light");
    }
    return primary.reflect * diagonal.reflect * (1 - obstruction * obstruction) * eyepiece;
}

double magnitude_loss(double throughput) {
    if (!(throughput > 0 && throughput <= 1)) {
        throw DesignError("a throughput is a share of the light");
    }
    return -2.5 * std::log10(throughput);
}

double years_until(const Coating& c, double share) {
    if (!(share > 0 && share < 1)) {
        throw DesignError("a share of what the coat reflected new, under all of it");
    }
    if (c.loss_a_year <= 0) {
        throw DesignError("a coat that does not age is never worth recoating");
    }
    // it loses a share of what it has each year
    return std::log(share) / std::log(1 - c.loss_a_year);
}

double collimation_tolerance(const Mirror& m, double wavelength) {
    return field(m, wavelength).coma_free / 2;
}

}  // namespace cl
