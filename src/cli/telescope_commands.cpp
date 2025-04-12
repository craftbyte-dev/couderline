#include <cmath>
#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/cell.hpp"
#include "couderline/cli.hpp"
#include "couderline/diagonal.hpp"
#include "couderline/error.hpp"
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
    text::Table rows({"part", "millimetres"});
    rows.row({"tube inside", text::fixed(t.inside, 1)});
    rows.row({"tube outside", text::fixed(t.outside, 1)});
    rows.row({"mirror face to diagonal", text::fixed(t.mirror_to_diagonal, 1)});
    rows.row({"diagonal to focus", text::fixed(t.throw_, 1)});
    rows.row({"diagonal to tube front", text::fixed(t.front, 1)});
    rows.row({"tube length", text::fixed(t.length, 1)});
    io.out << rows.str();
    describe(p.mirror, d, io.out);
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
    auto points = args.number("points");
    auto out = args.option("out");
    Project p = load(args);
    const Mirror& m = p.mirror;
    Cell c = cell_for(m);
    if (points) {
        if (*points != static_cast<int>(*points)) {
            throw UsageError("--points takes a whole number");
        }
        c.points = static_cast<int>(*points);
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

}  // namespace cl::cli
