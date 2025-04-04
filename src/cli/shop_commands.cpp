#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/cli.hpp"
#include "couderline/grinding.hpp"
#include "couderline/spherometer.hpp"
#include "couderline/text.hpp"
#include "couderline/units.hpp"

namespace cl::cli {

int grind_command(Args& args, Streams& io) {
    auto cut = args.quantity("cut", units::Kind::length);
    auto reading = args.quantity("reading", units::Kind::length);
    auto span = args.quantity("span", units::Kind::length);
    auto ball = args.quantity("ball", units::Kind::length);
    if (cut && reading) {
        throw UsageError("give the --cut, or a spherometer --reading, not both");
    }
    if (reading && !span) {
        throw UsageError("a spherometer --reading needs the --span of its feet");
    }
    Project p = load(args);
    const Mirror& m = p.mirror;
    double done = cut ? *cut : 0;
    char buf[200];
    if (reading) {
        Spherometer s{*span, ball ? *ball : 0};
        double radius = s.concave(*reading);
        // what that curve's sagitta is across the whole mirror
        Mirror now = m;
        now.focal = radius / 2;
        done = now.focal >= now.diameter ? now.sagitta() : m.sagitta();
        std::snprintf(buf, sizeof buf,
                      "the spherometer reads a radius of %s, a focal length of %s: %s mm cut\n",
                      units::mm(radius).c_str(), units::mm(radius / 2).c_str(),
                      text::fixed(done, 3).c_str());
        io.out << buf;
    }
    if (done > m.sagitta() * 1.05) {
        std::snprintf(buf, sizeof buf,
                      "the curve is %s mm deep, past the %s mm wanted: the focal length is short; "
                      "grind with the tool on top to flatten it\n",
                      text::fixed(done, 3).c_str(), text::fixed(m.sagitta(), 3).c_str());
        io.out << buf;
        return findings;
    }
    auto stages = schedule(m, done);
    text::Table t({"grit", "microns", "takes off", "wets", "done when"});
    for (const Stage& s : stages) {
        t.row({"#" + s.grit.name, text::fixed(s.grit.microns, 0), text::fixed(s.depth, 3),
               std::to_string(s.wets), s.done_when});
    }
    std::snprintf(buf, sizeof buf,
                  "%s mm of a %s mm sagitta to go; wets of about five minutes, a third diameter "
                  "stroke\n",
                  text::fixed(m.sagitta() - done > 0 ? m.sagitta() - done : 0, 3).c_str(),
                  text::fixed(m.sagitta(), 3).c_str());
    io.out << buf << t.str();
    std::snprintf(buf, sizeof buf, "%d wets in all, about %s hours at the stand\n",
                  total_wets(stages), text::fixed(total_wets(stages) * 5.0 / 60, 1).c_str());
    io.out << buf;
    return ok;
}

int spherometer_command(Args& args, Streams& io) {
    using units::Kind;
    auto span = args.quantity("span", Kind::length);
    auto ball = args.quantity("ball", Kind::length);
    auto reading = args.quantity("reading", Kind::length);
    auto radius = args.quantity("radius", Kind::length);
    auto focal = args.quantity("focal", Kind::length);
    auto resolution = args.quantity("resolution", Kind::length);
    bool convex = args.flag("convex");
    args.finish(0, 0);
    if (!span) {
        throw UsageError("give the --span from the gauge to a foot");
    }
    int given = (reading ? 1 : 0) + (radius ? 1 : 0) + (focal ? 1 : 0);
    if (given != 1) {
        throw UsageError("give one of a --reading, the --radius wanted or the --focal wanted");
    }
    Spherometer s{*span, ball ? *ball : 0};
    char buf[200];
    if (reading) {
        double r = convex ? s.convex(*reading) : s.concave(*reading);
        std::snprintf(buf, sizeof buf, "a radius of curvature of %s, a focal length of %s\n",
                      units::mm(r).c_str(), units::mm(r / 2).c_str());
        io.out << buf;
        double res = resolution ? *resolution : 0.01;
        std::snprintf(buf, sizeof buf, "read to %s mm, the radius is good to %s either way\n",
                      text::fixed(res, 3).c_str(), units::mm(s.uncertainty(*reading, res)).c_str());
        io.out << buf;
        return ok;
    }
    if (convex) {
        throw UsageError("--convex reads a tool; give its --reading");
    }
    double want = radius ? *radius : 2 * *focal;
    std::snprintf(buf, sizeof buf,
                  "a radius of %s reads %s mm on this spherometer when the curve is done\n",
                  units::mm(want).c_str(), text::fixed(s.reading(want), 3).c_str());
    io.out << buf;
    return ok;
}

}  // namespace cl::cli
