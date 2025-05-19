#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/cli.hpp"
#include "couderline/coating.hpp"
#include "couderline/eyepiece.hpp"
#include "couderline/field.hpp"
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

}  // namespace cl::cli
