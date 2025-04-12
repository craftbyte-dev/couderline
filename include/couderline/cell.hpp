#pragma once

#include <string>
#include <vector>

#include "couderline/mirror.hpp"

namespace cl {

/// A point a mirror rests on, millimetres from its centre.
struct Point {
    double x;
    double y;
};

/// The cell a mirror needs, and where its points go.
struct Cell {
    int points;
    std::vector<Point> layout;
    /// Why this many: the rule it came from.
    std::string reason;
};

/// How far a mirror lying on a ring at its edge sags at the centre under its own weight,
/// millimetres, by the elastic theory of a simply supported plate:
/// 3/16 (1 - nu)(5 + nu) rho g a^4 / (E t^2).
double edge_sag(const Mirror& m);

/// The part of that sag a refocus cannot take out, peak to valley on the surface: a quarter of
/// the sag's term in r^4, (1 + nu) / (5 + nu) of the sag.
double edge_figure_error(const Mirror& m);

/// The cell a mirror wants, by the rule of thumb mirror makers go by: three points to eight inches,
/// nine to sixteen, eighteen to twenty four and twenty seven beyond, a size up again for a
/// mirror thinner than a seventh of its diameter.
Cell cell_for(const Mirror& m);

/// Where `points` supports go, at typical radii from cell optimisations to start from: three at
/// seven tenths of the radius, nine as three inside and six outside, eighteen as six and twelve,
/// twenty seven as nine and eighteen. Throws DesignError for other counts.
std::vector<Point> cell_layout(const Mirror& m, int points);

/// The cell's points under the mirror's outline, as an SVG drawn in millimetres to print at size.
std::string cell_svg(const Mirror& m, const std::vector<Point>& points);

}  // namespace cl
