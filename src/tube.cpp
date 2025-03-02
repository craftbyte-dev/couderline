#include "couderline/tube.hpp"

#include <algorithm>

#include "couderline/error.hpp"

namespace cl {

double clearance(double diameter) {
    return std::max(25.0, diameter / 10);
}

Tube layout(const Mirror& m, const TubeParts& parts) {
    m.check();
    if (parts.focuser < 0 || parts.in_travel < 0 || parts.wall < 0 || parts.cell < 0) {
        throw DesignError("a tube's parts have sizes of nothing or more");
    }
    Tube t;
    t.inside = m.diameter + 2 * clearance(m.diameter);
    t.outside = t.inside + 2 * parts.wall;
    // from the diagonal's centre, out to the tube's outside, up the focuser, plus the travel kept
    t.throw_ = t.outside / 2 + parts.focuser + parts.in_travel;
    if (!(t.throw_ < m.focal / 2)) {
        throw DesignError("a focuser that far out puts the diagonal past half the focal length");
    }
    t.mirror_to_diagonal = m.focal - t.throw_;
    t.front = t.inside;
    t.length = parts.cell + t.mirror_to_diagonal + t.front;
    t.diagonal = stock_diagonal(m, t.throw_, parts.field);
    return t;
}

}  // namespace cl
