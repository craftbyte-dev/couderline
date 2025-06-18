#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "commands.hpp"
#include "couderline/balance.hpp"
#include "couderline/cassegrain.hpp"
#include "couderline/cell.hpp"
#include "couderline/cli.hpp"
#include "couderline/dew.hpp"
#include "couderline/diagonal.hpp"
#include "couderline/drawing.hpp"
#include "couderline/error.hpp"
#include "couderline/rocker.hpp"
#include "couderline/spider.hpp"
#include "couderline/text.hpp"
#include "couderline/thermal.hpp"
#include "couderline/tube.hpp"
#include "couderline/units.hpp"

namespace cl::cli {
namespace {

void describe(const Mirror& m, const Diagonal& d, std::ostream& out) {
    char buf[240];
    std::snprintf(buf, sizeof buf,
                  "diagonal %s minor axis, %s major, set %s off the axis towards the primary and "
                  "away from the focuser\n",
                  units::mm(d.minor).c_str(), units::mm(d.major()).c_str(),
                  units::mm(d.offset).c_str());
    out << buf;
    std::snprintf(buf, sizeof buf,
                  "it lights a field %s across fully, and blocks %s%% of the diameter, %s%% of the "
                  "light\n",
                  units::mm(d.field).c_str(), text::fixed(obstruction(m, d) * 100, 0).c_str(),
                  text::fixed(obstruction_area(m, d) * 100, 1).c_str());
    out << buf;
}

}  // namespace

int tube_command(Args& args, Streams& io) {
    auto out = args.option("out");
    bool as_json = args.flag("json");
    Project p = load(args);
    Tube t = layout(p.mirror, p.tube);
    Diagonal d = t.diagonal;
    if (p.diagonal) {
        // the diagonal the file names, if it is big enough for the throw
        Diagonal least = size_diagonal(p.mirror, t.throw_, 0);
        if (*p.diagonal < least.minor) {
            throw DesignError("a " + units::mm(*p.diagonal) + " diagonal is smaller than the " +
                              units::mm(least.minor) + " cone it must catch");
        }
        d.minor = *p.diagonal;
        d.field = lit_field(p.mirror, t.throw_, d.minor);
        d.offset = d.minor * (p.mirror.diameter - d.field) / (4 * p.mirror.focal);
    }
    if (as_json) {
        json::Value v = document("tube");
        v.put("inside", t.inside)
            .put("outside", t.outside)
            .put("mirrorToDiagonal", t.mirror_to_diagonal)
            .put("diagonalToFocus", t.throw_)
            .put("diagonalToFront", t.front)
            .put("length", t.length)
            .put("diagonal", json::Value::object()
                                 .put("minor", d.minor)
                                 .put("major", d.major())
                                 .put("offset", d.offset)
                                 .put("litField", d.field)
                                 .put("obstruction", obstruction(p.mirror, d)));
        io.out << v.str();
        return ok;
    }
    text::Table rows({"part", "millimetres"});
    rows.row({"tube inside", text::fixed(t.inside, 1)});
    rows.row({"tube outside", text::fixed(t.outside, 1)});
    rows.row({"mirror face to diagonal", text::fixed(t.mirror_to_diagonal, 1)});
    rows.row({"diagonal to focus", text::fixed(t.throw_, 1)});
    rows.row({"diagonal to tube front", text::fixed(t.front, 1)});
    rows.row({"tube length", text::fixed(t.length, 1)});
    io.out << rows.str();
    describe(p.mirror, d, io.out);
    if (out) {
        t.diagonal = d;
        save(*out, side_view_svg(p.mirror, t, p.tube));
        io.out << "wrote " << *out << ": the tube from the side, to scale\n";
    }
    return ok;
}

int diagonal_command(Args& args, Streams& io) {
    auto throw_ = args.quantity("throw", units::Kind::length);
    auto field = args.quantity("field", units::Kind::length);
    Project p = load(args);
    if (!throw_) {
        throw UsageError("give the --throw from the diagonal's centre to the focus");
    }
    Diagonal exact = size_diagonal(p.mirror, *throw_, field ? *field : 0);
    char buf[200];
    std::snprintf(buf, sizeof buf, "%s lights the field asked for; the stock size:\n",
                  units::mm(exact.minor).c_str());
    io.out << buf;
    describe(p.mirror, stock_diagonal(p.mirror, *throw_, field ? *field : 0), io.out);
    return ok;
}

int cell_command(Args& args, Streams& io) {
    auto points = args.whole("points", 3, 27);
    auto out = args.option("out");
    Project p = load(args);
    const Mirror& m = p.mirror;
    Cell c = cell_for(m);
    if (points) {
        c.points = *points;
        c.layout = cell_layout(m, c.points);
    }
    char buf[240];
    std::snprintf(
        buf, sizeof buf,
        "on a ring at its edge it would sag %s at the centre, %s of it beyond a refocus\n",
        units::fine(edge_sag(m)).c_str(), units::fine(edge_figure_error(m)).c_str());
    io.out << buf << c.reason << "\n";
    text::Table t({"point", "x", "y", "from centre"});
    for (std::size_t i = 0; i < c.layout.size(); ++i) {
        const Point& q = c.layout[i];
        t.row({std::to_string(i + 1), text::fixed(q.x, 1), text::fixed(q.y, 1),
               text::fixed(std::hypot(q.x, q.y), 1)});
    }
    io.out << t.str();
    if (out) {
        save(*out, cell_svg(m, c.layout));
        io.out << "wrote " << *out << "\n";
    }
    return ok;
}

namespace {

/// A difference of temperature: kelvin, or degrees Celsius or Fahrenheit, with no offset.
double difference(const std::string& text_) {
    std::string t = text::lower(text::trim(text_));
    double scale = 1;
    if (!t.empty() && (t.back() == 'c' || t.back() == 'k')) {
        t.pop_back();
    } else if (!t.empty() && t.back() == 'f') {
        t.pop_back();
        scale = 5.0 / 9.0;
    }
    auto v = text::number(t);
    if (!v) {
        throw UsageError("\"" + text_ + "\" is not a difference of temperature, as 8C");
    }
    return *v * scale;
}

}  // namespace

int cool_command(Args& args, Streams& io) {
    auto warmer = args.option("warmer");
    auto within = args.option("within");
    bool fan_on = args.flag("fan");
    Project p = load(args);
    if (!warmer) {
        throw UsageError("give how much --warmer than the night air the mirror is");
    }
    Cooling c = cooling(p.mirror, difference(*warmer), within ? difference(*within) : 0.5,
                        fan_on ? fan : still_air);
    char buf[240];
    std::snprintf(buf, sizeof buf,
                  "%s: a time constant of %s minutes; within %s of the air after %s minutes\n",
                  fan_on ? "with a fan" : "in still air", text::fixed(c.time_constant, 0).c_str(),
                  (within ? text::fixed(difference(*within), 1) : std::string("0.5")).c_str(),
                  text::fixed(c.minutes, 0).c_str());
    io.out << buf;
    std::snprintf(buf, sizeof buf, "the focus moves %s mm as it cools; touch it up after an hour\n",
                  text::fixed(c.focus_shift, 3).c_str());
    io.out << buf;
    return ok;
}

int cassegrain_command(Args& args, Streams& io) {
    using units::Kind;
    auto system_focal = args.quantity("system-focal", Kind::length);
    auto system_ratio = args.number("system-ratio");
    auto back = args.quantity("back", Kind::length);
    auto kind = args.option("kind");
    auto field_ = args.quantity("field", Kind::length);
    bool as_json = args.flag("json");
    Project p = load(args);
    const Mirror& m = p.mirror;
    if (system_focal.has_value() == system_ratio.has_value()) {
        throw UsageError("give the --system-focal or the --system-ratio, one of them");
    }
    double F = system_focal ? *system_focal : *system_ratio * m.diameter;
    Cassegrain which = cassegrain_kind(kind ? *kind : "classical");
    TwoMirror t = cl::cassegrain(m.diameter, m.focal, F, back ? *back : 0.1 * m.focal, which,
                                 field_ ? *field_ : 0);
    if (as_json) {
        json::Value v = document("cassegrain");
        v.put("kind", kind ? text::lower(*kind) : "classical")
            .put("magnification", t.magnification)
            .put("systemFocal", F)
            .put("spacing", t.spacing)
            .put("secondaryToFocus", t.to_focus)
            .put("secondaryCurvature", t.secondary_curvature)
            .put("secondaryDiameter", t.secondary_diameter)
            .put("obstruction", t.obstruction)
            .put("primaryConic", t.primary_conic)
            .put("secondaryConic", t.secondary_conic);
        io.out << v.str();
        return t.obstruction > 0.4 ? findings : ok;
    }
    text::Table rows({"", "value"});
    rows.row({"secondary magnification", text::fixed(t.magnification, 2)});
    rows.row({"system focal ratio", text::fixed(F / m.diameter, 1)});
    rows.row({"primary to secondary, mm", text::fixed(t.spacing, 1)});
    rows.row({"secondary to focus, mm", text::fixed(t.to_focus, 1)});
    rows.row({"secondary radius of curvature, mm", text::fixed(t.secondary_curvature, 1)});
    rows.row({"secondary diameter, mm", text::fixed(t.secondary_diameter, 1)});
    rows.row({"obstruction", text::fixed(t.obstruction, 2)});
    rows.row({"primary conic", text::fixed(t.primary_conic, 3)});
    rows.row({"secondary conic", text::fixed(t.secondary_conic, 3)});
    io.out << rows.str();
    char buf[200];
    std::snprintf(buf, sizeof buf,
                  "test the primary at its centre of curvature against a conic of %s:\n"
                  "  couderline zones --diameter %smm --focal %smm --conic %s\n",
                  text::fixed(t.primary_conic, 3).c_str(), text::fixed(m.diameter, 1).c_str(),
                  text::fixed(m.focal, 1).c_str(), text::fixed(t.primary_conic, 3).c_str());
    io.out << buf;
    return t.obstruction > 0.4 ? findings : ok;
}

int balance_command(Args& args, Streams& io) {
    auto heavier = args.quantity("heavier", units::Kind::mass);
    Project p = load(args);
    if (p.parts.empty()) {
        throw UsageError("the mirror file has no [balance] section to weigh the tube by");
    }
    if (heavier) {
        p.heavier = *heavier;
    }
    auto parts = placed_parts(p);
    Balance b = balance(parts);
    text::Table t({"part", "kg", "from the bottom, mm"});
    for (const Part& part : parts) {
        t.row({part.name, text::fixed(part.kg, 2), text::fixed(part.at, 0)});
    }
    io.out << t.str();
    char buf[240];
    std::snprintf(
        buf, sizeof buf,
        "%s kg in all, balancing %s mm up from the bottom: put the bearings' centre there\n",
        text::fixed(b.kg, 2).c_str(), text::fixed(b.centre, 0).c_str());
    io.out << buf;
    if (p.heavier > 0) {
        Tube tube = layout(p.mirror, p.tube);
        double eyepiece_at = p.tube.cell + tube.mirror_to_diagonal;
        double lever = eyepiece_at - b.centre;
        std::snprintf(buf, sizeof buf,
                      "an eyepiece %s kg heavier moves it %s mm; bearings of %s mm radius hold it "
                      "at a friction of %s\n",
                      text::fixed(p.heavier, 2).c_str(),
                      text::fixed(shift(parts, p.heavier, eyepiece_at), 0).c_str(),
                      text::fixed(bearing_radius(b.kg, p.heavier, lever, p.friction), 0).c_str(),
                      text::fixed(p.friction, 2).c_str());
        io.out << buf;
        double radius = bearing_radius(b.kg, p.heavier, lever, p.friction);
        // bearings past one and a half times the tube's radius are too big to build round it
        if (radius > 0.75 * tube.outside) {
            io.out << "too big to build round this tube: balance for the heavy eyepiece with a "
                      "sliding counterweight, or fit a friction brake\n";
            return findings;
        }
    }
    return ok;
}

int dew_command(Args& args, Streams& io) {
    using units::Kind;
    auto air = args.quantity("air", Kind::temperature);
    auto rh = args.option("humidity");
    auto diagonal = args.quantity("diagonal", Kind::length);
    auto finder = args.quantity("finder", Kind::length);
    auto eyepiece = args.quantity("eyepiece", Kind::length);
    auto margin = args.option("margin");
    auto volts = args.number("volts");
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (!air || !rh) {
        throw UsageError("give the --air temperature and its relative --humidity");
    }
    std::string h(text::trim(*rh));
    if (!h.empty() && h.back() == '%') {
        h.pop_back();
    }
    auto percent = text::number(h);
    if (!percent) {
        throw UsageError("--humidity: a percentage, as 85%");
    }
    double v = volts ? *volts : 12;
    if (!(v > 0)) {
        throw UsageError("--volts: more than nothing");
    }
    double m = margin ? difference(*margin) : 2;
    double dew = dew_point(*air, *percent);
    double spread = *air - dew;
    if (as_json) {
        json::Value parts = json::Value::array();
        auto add = [&](const char* name, std::optional<double> size, double area, double chill) {
            if (size) {
                parts.add(json::Value::object()
                              .put("part", name)
                              .put("size", *size)
                              .put("watts", heater_watts(area, *air, dew, m, chill)));
            }
        };
        add("diagonal", diagonal, diagonal ? diagonal_area(*diagonal) : 0, in_the_tube);
        add("finder", finder, finder ? lens_area(*finder) : 0, sees_the_sky);
        add("eyepiece", eyepiece, eyepiece ? lens_area(*eyepiece) : 0, sees_the_sky);
        json::Value doc = document("dew");
        doc.put("air", *air).put("dewPoint", dew).put("frost", dew < 0).put("parts", parts);
        io.out << doc.str();
        return spread < sees_the_sky + m ? findings : ok;
    }
    char buf[240];
    if (spread < 0) {
        std::snprintf(buf, sizeof buf, "frost point %s C, above the air: frost is forming\n",
                      text::fixed(dew, 1).c_str());
    } else {
        std::snprintf(buf, sizeof buf, "%s point %s C, %s C below the air\n",
                      dew < 0 ? "frost" : "dew", text::fixed(dew, 1).c_str(),
                      text::fixed(spread, 1).c_str());
    }
    io.out << buf;
    bool dews = false;
    struct Part {
        const char* name;
        std::optional<double> size;
        double area;
        double chill;
    };
    std::vector<Part> parts;
    if (diagonal) {
        parts.push_back({"diagonal", diagonal, diagonal_area(*diagonal), in_the_tube});
    }
    if (finder) {
        parts.push_back({"finder", finder, lens_area(*finder), sees_the_sky});
    }
    if (eyepiece) {
        parts.push_back({"eyepiece", eyepiece, lens_area(*eyepiece), sees_the_sky});
    }
    for (const Part& part : parts) {
        double w = heater_watts(part.area, *air, dew, m, part.chill);
        if (w == 0) {
            std::snprintf(buf, sizeof buf, "%s, %s: stays clear unheated\n", part.name,
                          units::mm(*part.size).c_str());
        } else {
            dews = true;
            std::snprintf(buf, sizeof buf, "%s, %s: %s W, %s mA at %s V\n", part.name,
                          units::mm(*part.size).c_str(), text::fixed(w, 2).c_str(),
                          text::fixed(1000 * w / v, 0).c_str(), text::fixed(v, 0).c_str());
        }
        io.out << buf;
    }
    if (spread < sees_the_sky + m) {
        dews = true;
        io.out << "anything that sees the sky will dew tonight: give it a shield or a heater\n";
    } else if (spread < in_the_tube + m + 3) {
        io.out << "close to dewing: watch the finder and the eyepieces as the night cools\n";
    }
    return dews ? findings : ok;
}

int rocker_command(Args& args, Streams& io) {
    auto bearing = args.quantity("bearing", units::Kind::length);
    auto rocker_kg = args.quantity("rocker", units::Kind::mass);
    auto pads = args.quantity("pads", units::Kind::length);
    auto azimuth_friction = args.number("azimuth-friction");
    Project p = load(args);
    if (p.parts.empty()) {
        throw UsageError("the mirror file has no [balance] section to weigh the tube by");
    }
    auto parts = placed_parts(p);
    Balance b = balance(parts);
    Tube tube = layout(p.mirror, p.tube);
    double lever = p.tube.cell + tube.mirror_to_diagonal - b.centre;
    if (!(lever > 0)) {
        throw DesignError("the tube balances above its eyepiece: there is no lever to push by");
    }
    // bearings big enough to hold the heavier eyepiece, unless they are too big to build round
    // the tube, as the balance command says; then the tube's own radius, a usual size
    double radius = tube.outside / 2;
    if (bearing) {
        radius = *bearing;
    } else if (p.heavier > 0) {
        double holding = bearing_radius(b.kg, p.heavier, lever, p.friction);
        if (holding <= 0.75 * tube.outside) {
            radius = std::max(holding, radius);
        }
    }
    double box = rocker_kg ? *rocker_kg : 0.6 * b.kg;
    double az = azimuth_friction ? *azimuth_friction : 0.1;
    // the pads that match the motions, then the motions on the pads given or on those
    Rocker matched = rocker(b.kg, box, radius, lever, 1, p.friction, az);
    double at = pads ? *pads : matched.matched_pads;
    Rocker r = rocker(b.kg, box, radius, lever, at, p.friction, az);
    char buf[240];
    std::snprintf(buf, sizeof buf,
                  "a %s kg tube on %s mm bearings, its eyepiece %s mm out, in a %s kg rocker box\n",
                  text::fixed(b.kg, 1).c_str(), text::fixed(radius, 0).c_str(),
                  text::fixed(lever, 0).c_str(), text::fixed(box, 1).c_str());
    io.out << buf;
    text::Table t({"altitude", "push up, N", "push round, N"});
    for (const Motion& m : r.motions) {
        t.row({text::fixed(m.altitude, 0), text::fixed(m.up, 2), text::fixed(m.round, 2)});
    }
    io.out << "with the azimuth pads at " << text::fixed(at, 0) << " mm\n" << t.str();
    std::snprintf(buf, sizeof buf, "pads at %s mm make the two pushes alike at 45 degrees\n",
                  text::fixed(matched.matched_pads, 0).c_str());
    io.out << buf;
    if (matched.matched_pads > 0.9 * p.mirror.diameter * 2) {
        io.out
            << "that is wider than a ground board is built: use a slicker pad or a lighter box\n";
        return findings;
    }
    if (matched.matched_pads < 50) {
        io.out << "that is too close in to stand on: use a stickier pad on the ground board\n";
        return findings;
    }
    return ok;
}

int spider_command(Args& args, Streams& io) {
    auto vanes = args.whole("vanes", 1, 8);
    auto width = args.quantity("width", units::Kind::length);
    bool curved = args.flag("curved");
    auto given = args.number("obstruction");
    Project p = load(args);
    double o = 0;
    if (given) {
        o = *given;
    } else if (p.telescope == Project::Telescope::newtonian) {
        Tube t = layout(p.mirror, p.tube);
        o = obstruction(p.mirror, t.diagonal);
    }
    Spider s{vanes.value_or(4), width ? *width : 0.5, curved};
    SpiderCost c = spider_cost(p.mirror, s, o);
    char buf[240];
    std::snprintf(buf, sizeof buf, "%d %s vanes %s mm wide block %s%% of the light\n", s.vanes,
                  curved ? "curved" : "straight", text::fixed(s.width, 1).c_str(),
                  text::fixed(100 * c.blocked, 2).c_str());
    io.out << buf;
    if (c.spikes == 0) {
        io.out << "no spikes: the curved vanes spread their light in a faint halo round the star\n";
    } else {
        std::snprintf(buf, sizeof buf,
                      "%d spikes on a bright star, each reaching about %s times the Airy disc's "
                      "radius\n",
                      c.spikes, text::fixed(c.spread, 0).c_str());
        io.out << buf;
    }
    std::snprintf(buf, sizeof buf,
                  "the vanes scatter %s%% of a star's light; the diagonal's shadow "
                  "takes %s%%\n",
                  text::fixed(100 * c.in_spikes, 2).c_str(), text::fixed(100 * o * o, 1).c_str());
    io.out << buf;
    if (c.blocked > 0.02) {
        io.out << "that is a lot for a spider: thinner vanes hold a diagonal as well\n";
        return findings;
    }
    return ok;
}

}  // namespace cl::cli
