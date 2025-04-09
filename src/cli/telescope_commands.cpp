#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/cli.hpp"
#include "couderline/diagonal.hpp"
#include "couderline/error.hpp"
#include "couderline/text.hpp"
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

}  // namespace cl::cli
