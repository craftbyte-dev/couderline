#include "couderline/balance.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {

Balance balance(const std::vector<Part>& parts) {
    double kg = 0;
    double moment = 0;
    for (const Part& p : parts) {
        if (!(p.kg >= 0) || !std::isfinite(p.at)) {
            throw DesignError(p.name + ": a weight of nothing or more, somewhere on the tube");
        }
        kg += p.kg;
        moment += p.kg * p.at;
    }
    if (!(kg > 0)) {
        throw DesignError("a tube with nothing on it has no balance");
    }
    return {kg, moment / kg};
}

double counterweight(const std::vector<Part>& parts, double want, double at) {
    Balance b = balance(parts);
    if (std::abs(at - want) < 1) {
        throw DesignError("a weight at the balance point moves nothing");
    }
    // (moment + w at) / (kg + w) = want
    return b.kg * (b.centre - want) / (want - at);
}

double bearing_radius(double tube_kg, double extra, double lever, double friction) {
    if (!(tube_kg > 0) || !(extra >= 0) || !(lever >= 0) || !(friction > 0 && friction < 1)) {
        throw DesignError("a tube's weight, an eyepiece's, a lever and a friction under one");
    }
    // friction torque friction * W * r holds the extra moment extra * lever
    return extra * lever / (friction * tube_kg);
}

double shift(const std::vector<Part>& parts, double extra, double at) {
    std::vector<Part> more = parts;
    more.push_back({"extra", extra, at});
    return balance(more).centre - balance(parts).centre;
}

}  // namespace cl
