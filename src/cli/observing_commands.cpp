#include <cmath>
#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/cli.hpp"
#include "couderline/coating.hpp"
#include "couderline/eyepiece.hpp"
#include "couderline/field.hpp"
#include "couderline/mtf.hpp"
#include "couderline/performance.hpp"
#include "couderline/text.hpp"
#include "couderline/units.hpp"

namespace cl::cli {

int eyepiece_command(Args& args, Streams& io) {
    auto focal = args.quantity("eyepiece", units::Kind::length);
    auto apparent = args.number("apparent");
    auto stop = args.quantity("stop", units::Kind::length);
    auto barlow = args.number("barlow");
    Project p = load(args);
    const Mirror& m = p.mirror;
    char buf[200];
    if (focal) {
        Eyepiece e{*focal, apparent ? *apparent : 50, stop ? *stop : 0, barlow ? *barlow : 1};
        View v = view(m, e);
        std::snprintf(buf, sizeof buf, "%s power, a %s mm exit pupil, %s degrees of sky\n",
                      text::fixed(v.magnification, 0).c_str(), text::fixed(v.exit_pupil, 1).c_str(),
                      text::fixed(v.true_field, 2).c_str());
        io.out << buf;
        if (v.magnification > highest_power(m)) {
            io.out
                << "that is past twice the aperture in millimetres: only on the steadiest nights\n";
            return findings;
        }
        if (v.exit_pupil > 7) {
            io.out << "the exit pupil is wider than a dark adapted eye's: light is lost\n";
            return findings;
        }
        return ok;
    }
    if (!p.eyepieces.empty()) {
        text::Table owned({"eyepiece", "power", "exit pupil", "true field", ""});
        for (const auto& [name, e] : p.eyepieces) {
            View v = view(m, e);
            std::string note = v.magnification > highest_power(m) ? "too high"
                               : v.exit_pupil > 7                 ? "pupil wider than the eye"
                                                                  : "";
            owned.row({name, text::fixed(v.magnification, 0), text::fixed(v.exit_pupil, 1),
                       text::fixed(v.true_field, 2), note});
        }
        io.out << owned.str();
        return ok;
    }
    std::snprintf(buf, sizeof buf, "powers worth using: %s to %s\n",
                  text::fixed(lowest_power(m), 0).c_str(),
                  text::fixed(highest_power(m), 0).c_str());
    io.out << buf;
    text::Table t({"eyepiece", "power", "exit pupil", "field at 50 degrees"});
    for (double f : suggested_set(m)) {
        View v = view(m, Eyepiece{f});
        t.row({text::fixed(f, 0) + " mm", text::fixed(v.magnification, 0),
               text::fixed(v.exit_pupil, 1), text::fixed(v.true_field, 2)});
    }
    io.out << t.str();
    return ok;
}

int sky_command(Args& args, Streams& io) {
    auto obstruction = args.number("obstruction");
    auto coat = args.option("coating");
    bool as_json = args.flag("json");
    Project p = load(args);
    const Mirror& m = p.mirror;
    double o = obstruction ? *obstruction : 0;
    Performance s = performance(m, o, p.wavelength);
    if (as_json) {
        json::Value v = document("sky");
        v.put("dawes", s.dawes)
            .put("rayleigh", s.rayleigh)
            .put("sparrow", s.sparrow)
            .put("lightGrasp", s.light_grasp)
            .put("limitingMagnitude", s.limiting_magnitude)
            .put("airyRadius", s.airy_radius)
            .put("peak", s.peak)
            .put("contrastAperture", s.contrast_aperture);
        if (coat) {
            const Coating& c = coating(*coat);
            v.put("throughput", throughput(c, c, o));
        }
        io.out << v.str();
        return ok;
    }
    text::Table t({"measure", "value"});
    t.row({"Dawes's limit, arc seconds", text::fixed(s.dawes, 2)});
    t.row({"Rayleigh's limit", text::fixed(s.rayleigh, 2)});
    t.row({"Sparrow's limit", text::fixed(s.sparrow, 2)});
    t.row({"light against the eye", text::fixed(s.light_grasp, 0)});
    t.row({"faintest star", text::fixed(s.limiting_magnitude, 1)});
    t.row({"Airy disc radius, microns", text::fixed(s.airy_radius * 1000, 1)});
    if (o > 0) {
        t.row({"central peak against clear", text::fixed(s.peak, 2)});
        t.row({"aperture for the same contrast", text::fixed(s.contrast_aperture, 0)});
    }
    if (coat) {
        const Coating& c = coating(*coat);
        double through = throughput(c, c, o);
        t.row({"light reaching the eye", text::fixed(through, 2)});
        t.row({"magnitudes that costs", text::fixed(magnitude_loss(through), 2)});
    }
    io.out << t.str();
    return ok;
}

int field_command(Args& args, Streams& io) {
    Project p = load(args);
    const Mirror& m = p.mirror;
    Field f = field(m, p.wavelength);
    char buf[240];
    std::snprintf(buf, sizeof buf,
                  "coma free field %s mm across at the focus, %s minutes of arc of sky\n",
                  text::fixed(f.coma_free, 2).c_str(), text::fixed(f.coma_free_arcmin, 1).c_str());
    io.out << buf;
    std::snprintf(buf, sizeof buf,
                  "collimate to within %s mm: the primary's axis on the eyepiece's\n",
                  text::fixed(collimation_tolerance(m, p.wavelength), 2).c_str());
    io.out << buf;
    std::snprintf(buf, sizeof buf,
                  "depth of focus %s mm either way; %s mm stays sharp on a flat sensor\n",
                  text::fixed(f.depth_of_focus, 3).c_str(), text::fixed(f.flat, 1).c_str());
    io.out << buf;
    if (m.focal_ratio() < 4.5) {
        io.out << "a mirror this fast wants a coma corrector for wide fields and cameras\n";
    }
    return ok;
}

int mtf_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto obstruction = args.number("obstruction");
    auto rms = args.number("rms");
    auto steps = args.number("steps");
    Project p = load(args);
    int n = 10;
    if (steps) {
        if (*steps != std::floor(*steps) || *steps < 2 || *steps > 200) {
            throw UsageError("--steps: a whole number from 2 to 200");
        }
        n = static_cast<int>(*steps);
    }
    double o = obstruction ? *obstruction : 0;
    double w = rms ? *rms : 0;
    auto curve = mtf_curve(p.mirror.diameter, p.wavelength, o, w, n);
    if (as_json) {
        json::Value list = json::Value::array();
        for (const MtfPoint& c : curve) {
            list.add(json::Value::object()
                         .put("frequency", c.frequency)
                         .put("perArcsecond", c.per_arcsecond)
                         .put("clear", c.clear)
                         .put("obstructed", c.obstructed)
                         .put("figured", c.figured));
        }
        json::Value v = document("mtf");
        v.put("obstruction", o).put("rms", w).put("points", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"cutoff", "per arcsec", "clear", "obstructed", "figured"});
    const MtfPoint* worst = &curve.front();
    for (const MtfPoint& c : curve) {
        if (c.clear - c.figured > worst->clear - worst->figured) {
            worst = &c;
        }
        t.row({text::fixed(c.frequency, 2), text::fixed(c.per_arcsecond, 3),
               text::fixed(c.clear, 3), text::fixed(c.obstructed, 3), text::fixed(c.figured, 3)});
    }
    io.out << t.str();
    char buf[240];
    std::snprintf(buf, sizeof buf, "the cutoff is %s cycles an arcsecond at %s nm\n",
                  text::fixed(curve.back().per_arcsecond, 3).c_str(),
                  text::fixed(p.wavelength, 0).c_str());
    io.out << buf;
    if (worst->clear - worst->figured > 0.0005) {
        std::snprintf(buf, sizeof buf,
                      "the obstruction and the figure cost most at %s of the cutoff, detail of "
                      "%s arcseconds: %s of the contrast a clear perfect mirror gives\n",
                      text::fixed(worst->frequency, 2).c_str(),
                      text::fixed(1 / worst->per_arcsecond, 2).c_str(),
                      text::fixed(worst->figured / worst->clear, 2).c_str());
        io.out << buf;
    }
    if (w > 0.2) {
        io.out << "past a fifth of a wave rms Shannon's rule is only a rough guide\n";
    }
    return ok;
}

}  // namespace cl::cli
