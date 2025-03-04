#include "couderline/eyepiece.hpp"

#include <algorithm>
#include <cmath>

#include "couderline/error.hpp"

namespace cl {
namespace {

constexpr double pi = 3.14159265358979323846;

/// Eyepiece focal lengths as they are commonly sold, millimetres.
const std::vector<double>& sold() {
    static const std::vector<double> all = {3,  4,  5,  6,  7,  8,  9,  10, 11, 12,
                                            13, 14, 15, 17, 18, 20, 22, 24, 25, 26,
                                            28, 30, 32, 35, 38, 40, 41, 50, 55};
    return all;
}

double nearest_sold(double want) {
    const auto& all = sold();
    return *std::min_element(all.begin(), all.end(), [want](double a, double b) {
        return std::abs(std::log(a / want)) < std::abs(std::log(b / want));
    });
}

}  // namespace

View view(const Mirror& m, const Eyepiece& e) {
    m.check();
    if (!(e.focal > 0) || !(e.barlow >= 1) || !(e.apparent > 0 && e.apparent < 130) ||
        e.field_stop < 0) {
        throw DesignError(
            "an eyepiece has a focal length, a field under 130 degrees, and a "
            "Barlow of one or more");
    }
    double focal = m.focal * e.barlow;
    View v;
    v.magnification = focal / e.focal;
    v.exit_pupil = m.diameter / v.magnification;
    if (e.field_stop > 0) {
        v.true_field = e.field_stop / focal * 180 / pi;
    } else {
        v.true_field = e.apparent / v.magnification;
    }
    return v;
}

double lowest_power(const Mirror& m, double pupil) {
    m.check();
    if (!(pupil > 0 && pupil <= 9)) {
        throw DesignError("an eye's pupil opens to a few millimetres");
    }
    return m.diameter / pupil;
}

double highest_power(const Mirror& m) {
    m.check();
    return 2 * m.diameter;
}

std::vector<double> suggested_set(const Mirror& m, double pupil) {
    lowest_power(m, pupil);
    std::vector<double> out;
    for (double exit : {pupil, 4.0, 2.0, 1.0, 0.5}) {
        double f = nearest_sold(exit * m.focal_ratio());
        if (out.empty() || std::abs(f - out.back()) > 1e-9) {
            out.push_back(f);
        }
    }
    return out;
}

}  // namespace cl
