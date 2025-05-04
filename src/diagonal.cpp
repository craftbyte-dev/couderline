#include "couderline/diagonal.hpp"

#include <cmath>

#include "couderline/error.hpp"

namespace cl {

double Diagonal::major() const {
    return minor * std::sqrt(2.0);
}

namespace {

void check_throw(const Mirror& m, double throw_) {
    m.check();
    if (!(throw_ > 0) || !(throw_ < m.focal * 0.5)) {
        throw DesignError("the diagonal stands between the focus and half way to the mirror");
    }
}

Diagonal make(const Mirror& m, double throw_, double minor) {
    Diagonal d;
    d.minor = minor;
    d.field = lit_field(m, throw_, minor);
    // the cone's axis meets the diagonal off its centre, by a quarter of the minor axis times the
    // cone's slope, towards the primary and away from the focuser
    d.offset = minor * (m.diameter - d.field) / (4 * m.focal);
    return d;
}

}  // namespace

Diagonal size_diagonal(const Mirror& m, double throw_, double field) {
    check_throw(m, throw_);
    if (!(field >= 0) || !(field < m.diameter)) {
        throw DesignError("a fully lit field is smaller than the mirror");
    }
    double minor = field + (m.diameter - field) * throw_ / m.focal;
    if (minor >= m.diameter * 0.5) {
        throw DesignError("a diagonal that big would block half the mirror; a shorter throw");
    }
    return make(m, throw_, minor);
}

double lit_field(const Mirror& m, double throw_, double minor) {
    check_throw(m, throw_);
    // minor = f + (D - f) L / F, solved for f
    double f = (minor * m.focal - m.diameter * throw_) / (m.focal - throw_);
    return f > 0 ? f : 0;
}

const std::vector<double>& stock_diagonals() {
    // to 114 mm the usual metric sizes; above that the inch sizes big Dobsonians use
    static const std::vector<double> sizes = {17, 21, 25,  32,  38,  44,  50,  56, 63,
                                              70, 82, 100, 114, 127, 152, 178, 203};
    return sizes;
}

Diagonal stock_diagonal(const Mirror& m, double throw_, double field) {
    Diagonal want = size_diagonal(m, throw_, field);
    for (double s : stock_diagonals()) {
        if (s >= want.minor - 1e-9) {
            return make(m, throw_, s);
        }
    }
    throw DesignError("no stock diagonal is that big");
}

double obstruction(const Mirror& m, const Diagonal& d) {
    return d.minor / m.diameter;
}

double obstruction_area(const Mirror& m, const Diagonal& d) {
    double o = obstruction(m, d);
    return o * o;
}

}  // namespace cl
