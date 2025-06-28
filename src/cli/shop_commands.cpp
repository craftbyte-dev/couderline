#include <cmath>
#include <cstdio>
#include <optional>
#include <string>

#include "commands.hpp"
#include "couderline/cli.hpp"
#include "couderline/grinding.hpp"
#include "couderline/lap.hpp"
#include "couderline/measure.hpp"
#include "couderline/spherometer.hpp"
#include "couderline/text.hpp"
#include "couderline/units.hpp"

namespace cl::cli {

int grind_command(Args& args, Streams& io) {
    auto cut = args.quantity("cut", units::Kind::length);
    auto reading = args.quantity("reading", units::Kind::length);
    auto span = args.quantity("span", units::Kind::length);
    auto ball = args.quantity("ball", units::Kind::length);
    bool as_json = args.flag("json");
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
    if (as_json) {
        json::Value list = json::Value::array();
        for (std::size_t i = 0; i < stages.size(); ++i) {
            const Stage& s = stages[i];
            list.add(json::Value::object()
                         .put("grit", s.grit.name)
                         .put("microns", s.grit.microns)
                         .put("depth", s.depth)
                         .put("wets", s.wets)
                         .put("gritGrams", grit_for(s, m.diameter))
                         .put("glassGrams", glass_for(m, s, i == 0, done)));
        }
        json::Value v = document("grind");
        v.put("sagitta", m.sagitta()).put("cut", done).put("wets", total_wets(stages));
        v.put("stages", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"grit", "microns", "takes off", "wets", "grit, g", "done when"});
    double hogged = 0;
    double smoothed = 0;
    double grit_total = 0;
    for (std::size_t i = 0; i < stages.size(); ++i) {
        const Stage& s = stages[i];
        double g = grit_for(s, m.diameter);
        grit_total += g;
        (i == 0 ? hogged : smoothed) += glass_for(m, s, i == 0, done);
        t.row({"#" + s.grit.name, text::fixed(s.grit.microns, 0), text::fixed(s.depth, 3),
               std::to_string(s.wets), text::fixed(g, 0), s.done_when});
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
    std::snprintf(buf, sizeof buf,
                  "the curve takes out %s g of glass and the finer grits %s g more; have %s g "
                  "of grit in all\n",
                  text::fixed(hogged, 0).c_str(), text::fixed(smoothed, 0).c_str(),
                  text::fixed(grit_total, 0).c_str());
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

int measure_command(Args& args, Streams& io) {
    using units::Kind;
    auto tape = args.quantity("tape", Kind::length);
    auto source = args.quantity("source", Kind::length);
    auto image = args.quantity("image", Kind::length);
    auto sun = args.quantity("sun", Kind::length);
    auto to = args.quantity("to", Kind::length);
    bool as_json = args.flag("json");
    int ways = (tape ? 1 : 0) + (source || image ? 1 : 0) + (sun ? 1 : 0);
    if (ways != 1) {
        throw UsageError("give one of --tape, --source with --image, or --sun");
    }
    if ((source != std::nullopt) != (image != std::nullopt)) {
        throw UsageError("--source and --image go together");
    }
    Measured m = tape     ? from_tape(*tape, to ? *to : 1)
                 : source ? from_conjugates(*source, *image, to ? *to : 1)
                          : from_sun(*sun, to ? *to : 0.1);
    // a design to compare with is optional: only look for one if something was given for it
    std::optional<Project> design;
    std::vector<std::string> rest = args.finish(0, 1);
    if (!rest.empty()) {
        design = read_project(rest.front());
    }
    if (as_json) {
        json::Value v = document("measure");
        v.put("curvature", m.curvature).put("uncertainty", m.uncertainty).put("focal", m.focal());
        if (design) {
            const Mirror& want = design->mirror;
            v.put("designed", want.curvature())
                .put("off", m.curvature - want.curvature())
                .put("sagittaToGo", sagitta_to_go(want, m.curvature));
        }
        io.out << v.str();
        return ok;
    }
    char buf[240];
    std::snprintf(buf, sizeof buf, "radius of curvature %s give or take %s, focal length %s\n",
                  units::mm(m.curvature).c_str(), units::mm(m.uncertainty).c_str(),
                  units::mm(m.focal()).c_str());
    io.out << buf;
    if (!design) {
        return ok;
    }
    const Mirror& want = design->mirror;
    double off = m.curvature - want.curvature();
    std::snprintf(buf, sizeof buf, "f/%s against the f/%s designed, %s %s\n",
                  text::fixed(m.focal() / want.diameter, 2).c_str(),
                  text::fixed(want.focal_ratio(), 2).c_str(), units::mm(std::abs(off)).c_str(),
                  off > 0 ? "long" : "short");
    io.out << buf;
    if (std::abs(off) <= m.uncertainty) {
        io.out << "the difference is inside what the measurement can tell\n";
        return ok;
    }
    if (std::abs(off) <= 0.01 * want.curvature()) {
        io.out << "within one percent of the design: make the tube to suit\n";
        return ok;
    }
    double go = sagitta_to_go(want, m.curvature);
    if (go > 0) {
        std::snprintf(buf, sizeof buf, "grind %s mm deeper at the centre to reach the design\n",
                      text::fixed(go, 3).c_str());
    } else {
        std::snprintf(buf, sizeof buf,
                      "the curve is %s mm deeper than designed: work tool on top to lengthen it, "
                      "or redesign the tube for this focal length\n",
                      text::fixed(-go, 3).c_str());
    }
    io.out << buf;
    return findings;
}

int lap_command(Args& args, Streams& io) {
    using units::Kind;
    auto facet = args.quantity("facet", Kind::length);
    auto channel = args.quantity("channel", Kind::length);
    auto pitch = args.quantity("pitch", Kind::length);
    auto room = args.quantity("room", Kind::temperature);
    auto out = args.option("out");
    bool as_json = args.flag("json");
    Project p = load(args);
    Lap l = lap(p.mirror, facet ? *facet : 0, channel ? *channel : 0, pitch ? *pitch : 6);
    if (as_json) {
        json::Value facets = json::Value::array();
        for (const Facet& f : l.facets) {
            facets.add(json::Value::object().put("x", f.x).put("y", f.y).put("inside", f.inside));
        }
        json::Value v = document("lap");
        v.put("diameter", l.diameter)
            .put("facet", l.facet)
            .put("channel", l.channel)
            .put("offset", l.offset)
            .put("whole", l.whole)
            .put("cut", l.part)
            .put("area", l.area)
            .put("grams", l.grams);
        if (room) {
            v.put("gugolz", pitch_grade(*room));
        }
        v.put("facets", facets);
        if (out) {
            save(*out, lap_svg(l));
        }
        io.out << v.str();
        return ok;
    }
    char buf[240];
    std::snprintf(buf, sizeof buf, "a %s lap of %s facets with %s channels, set off %s\n",
                  units::mm(l.diameter).c_str(), units::mm(l.facet).c_str(),
                  units::mm(l.channel).c_str(), units::mm(l.offset).c_str());
    io.out << buf;
    std::snprintf(
        buf, sizeof buf, "%d facets whole and %d cut at the edge, %s%% of the lap\n", l.whole,
        l.part,
        text::fixed(100 * l.area / (3.14159265358979 * l.diameter * l.diameter / 4), 0).c_str());
    io.out << buf;
    std::snprintf(buf, sizeof buf,
                  "%s g of pitch at %s thick; melt half as much again for the pour\n",
                  text::fixed(l.grams, 0).c_str(), units::mm(l.thickness).c_str());
    io.out << buf;
    if (room) {
        std::snprintf(buf, sizeof buf, "for a room at %s C, Gugolz %d or a pitch as hard\n",
                      text::fixed(*room, 0).c_str(), pitch_grade(*room));
        io.out << buf;
    }
    if (out) {
        save(*out, lap_svg(l));
        io.out << "the lap drawn in " << *out << "\n";
    }
    return ok;
}

}  // namespace cl::cli
