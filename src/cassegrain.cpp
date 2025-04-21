#include "couderline/cassegrain.hpp"

#include <cmath>

#include "couderline/error.hpp"
#include "couderline/text.hpp"

namespace cl {

Cassegrain cassegrain_kind(std::string_view name) {
    std::string n = text::lower(name);
    if (n == "classical") {
        return Cassegrain::classical;
    }
    if (n == "dall-kirkham" || n == "dall kirkham" || n == "dk") {
        return Cassegrain::dall_kirkham;
    }
    if (n == "pressman-camichel" || n == "pressman camichel") {
        return Cassegrain::pressman_camichel;
    }
    throw InputError("\"" + std::string(name) +
                     "\" is not classical, dall-kirkham or pressman-camichel");
}

TwoMirror cassegrain(double D, double f1, double F, double back, Cassegrain kind, double field) {
    if (!(D > 0) || !(f1 >= D) || !(F > f1 * 1.5)) {
        throw DesignError(
            "a Cassegrain's focal length is well over its primary's, and the primary "
            "slower than f/1");
    }
    if (!(back >= 0) || !(field >= 0)) {
        throw DesignError("the focus stands behind the primary, and the field is nothing or more");
    }
    TwoMirror t;
    double m = F / f1;
    t.magnification = m;
    // the secondary takes the primary's focus, `inside` in front of it, to the final focus
    // m times as far behind it: m (f1 - d) = d + back
    t.spacing = (m * f1 - back) / (m + 1);
    t.inside = f1 - t.spacing;
    t.to_focus = t.spacing + back;
    if (!(t.inside > 0) || !(t.spacing > 0)) {
        throw DesignError("the focus that far behind the primary leaves no room for a secondary");
    }
    // a convex mirror imaging a virtual object `inside` to `to_focus`: 2 p q / (q - p)
    t.secondary_curvature = 2 * t.inside * t.to_focus / (t.to_focus - t.inside);
    t.height_ratio = t.inside / f1;
    // the cone's width at the secondary, and the field's chief rays spread there
    t.secondary_diameter = D * t.height_ratio + field * t.spacing / F;
    t.obstruction = t.secondary_diameter / D;
    double k = t.height_ratio;
    double balance = std::pow((m + 1) / (m - 1), 2);
    double lever = k * std::pow(m - 1, 3) / std::pow(m, 3);
    switch (kind) {
        case Cassegrain::classical:
            t.primary_conic = -1;
            t.secondary_conic = -balance;
            break;
        case Cassegrain::dall_kirkham:
            t.secondary_conic = 0;
            t.primary_conic = -1 + lever * balance;
            break;
        case Cassegrain::pressman_camichel:
            t.primary_conic = 0;
            t.secondary_conic = 1 / lever - balance;
            break;
    }
    return t;
}

}  // namespace cl
