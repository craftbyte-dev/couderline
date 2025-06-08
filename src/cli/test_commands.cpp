#include <cmath>
#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/astigmatism.hpp"
#include "couderline/cli.hpp"
#include "couderline/foucault.hpp"
#include "couderline/mask.hpp"
#include "couderline/ronchi.hpp"
#include "couderline/startest.hpp"
#include "couderline/text.hpp"
#include "couderline/tolerance.hpp"
#include "couderline/units.hpp"
#include "couderline/worksheet.hpp"

namespace cl::cli {

/// The screen and tester a command uses: the file's, changed by --zones, --hole, --source and
/// --wavelength.
void tester_options(Args& args, Project& p) {
    auto zones = args.whole("zones", 2, 20);
    auto hole = args.quantity("hole", units::Kind::length);
    auto source = args.option("source");
    auto wavelength = args.quantity("wavelength", units::Kind::wavelength);
    auto read_at = args.option("read-at");
    foucault::ReadAt at = p.zones.empty() ? foucault::ReadAt::middle : p.zones.front().at;
    if (read_at) {
        std::string v = text::lower(*read_at);
        if (v != "middle" && v != "area") {
            throw UsageError("--read-at is middle or area");
        }
        at = v == "area" ? foucault::ReadAt::area : foucault::ReadAt::middle;
        for (auto& z : p.zones) {
            z.at = at;
        }
    }
    if (zones || hole) {
        int n = zones ? *zones : static_cast<int>(p.zones.size());
        p.zones = foucault::screen(p.mirror, n, hole ? *hole : 0, at);
    }
    if (source) {
        std::string s = text::lower(*source);
        if (s != "moving" && s != "fixed") {
            throw UsageError("--source is moving or fixed");
        }
        p.source = s == "moving" ? foucault::Source::moving : foucault::Source::fixed;
    }
    if (wavelength) {
        if (!(*wavelength > 300 && *wavelength < 1200)) {
            throw UsageError("--wavelength is one the eye or a camera sees");
        }
        p.wavelength = *wavelength;
    }
}

Project load_tested(Args& args) {
    std::vector<std::string> rest;
    for (const char* name : {"zones", "hole", "source", "wavelength", "read-at"}) {
        if (auto v = args.option(name)) {
            rest.insert(rest.end(), {std::string("--") + name, *v});
        }
    }
    Project p = load(args);
    Args tester(rest);
    tester_options(tester, p);
    tester.finish(0, 0);
    return p;
}

int zones_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    Project p = load_tested(args);

    auto readings = foucault::readings(p.mirror, p.zones, p.source);
    if (as_json) {
        json::Value list = json::Value::array();
        for (std::size_t i = 0; i < p.zones.size(); ++i) {
            const auto& z = p.zones[i];
            list.add(json::Value::object()
                         .put("inner", z.inner)
                         .put("outer", z.outer)
                         .put("middle", z.centre())
                         .put("reading", readings[i])
                         .put("tolerance",
                              zone_tolerance(p.mirror, z.centre(), p.wavelength, p.source)));
        }
        json::Value v = document("zones");
        v.put("source", p.source == foucault::Source::moving ? "moving" : "fixed")
            .put("zones", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"zone", "inner", "outer", "middle", "reading", "tolerance"});
    for (std::size_t i = 0; i < p.zones.size(); ++i) {
        const auto& z = p.zones[i];
        t.row({std::to_string(i + 1), text::fixed(z.inner, 1), text::fixed(z.outer, 1),
               text::fixed(z.centre(), 1), text::fixed(readings[i], 3),
               text::fixed(zone_tolerance(p.mirror, z.centre(), p.wavelength, p.source), 3)});
    }
    char buf[160];
    std::snprintf(buf, sizeof buf, "%zu zones of equal area, the source %s; millimetres\n",
                  p.zones.size(), p.source == foucault::Source::moving ? "moving" : "fixed");
    io.out << buf << t.str();
    return ok;
}

int mask_command(Args& args, Streams& io) {
    auto out = args.option("out");
    auto spread = args.number("spread");
    Project p = load_tested(args);
    std::string title = p.name.empty() ? "Couder screen" : "Couder screen for " + p.name;
    std::string svg = mask_svg(p.mirror, p.zones, spread ? *spread : 12, title);
    if (!out) {
        io.out << svg;
        return ok;
    }
    save(*out, svg);
    io.out << "wrote " << *out << ": " << p.zones.size()
           << " zones; print it at 100% and check the bar against a ruler\n";
    return ok;
}

int ronchi_command(Args& args, Streams& io) {
    auto lpi = args.number("lpi");
    auto offset = args.quantity("offset", units::Kind::length);
    auto out = args.option("out");
    auto pixels = args.whole("pixels", 20, 2000);
    bool strip = args.flag("strip");
    Project p = load(args);
    if (strip) {
        // a pair inside and a pair outside, as far out as the offset given or 6 mm
        double o = offset ? std::abs(*offset) : 6;
        std::string svg_ = ronchi::strip_svg(p.mirror, lpi ? *lpi : 100, {-o, -o / 2, o / 2, o});
        if (!out) {
            io.out << svg_;
            return ok;
        }
        save(*out, svg_);
        io.out << "wrote " << *out << ": four ronchigrams from " << text::fixed(-o, 1) << " to "
               << text::fixed(o, 1) << " mm\n";
        return ok;
    }
    if (!offset) {
        throw UsageError(
            "give the grating's --offset from the centre of curvature, as -6mm inside");
    }
    ronchi::Grating g{lpi ? *lpi : 100, *offset};
    std::string svg = ronchi::svg(p.mirror, g, pixels.value_or(240));
    char buf[200];
    std::snprintf(
        buf, sizeof buf,
        "a %s line grating %s %s the centre of curvature: about %s bands across a sphere\n",
        text::fixed(g.lpi, 0).c_str(), units::mm(std::abs(g.offset)).c_str(),
        g.offset < 0 ? "inside" : "outside", text::fixed(ronchi::bands(p.mirror, g), 1).c_str());
    if (!out) {
        io.out << svg;
        return ok;
    }
    save(*out, svg);
    io.out << buf << "wrote " << *out << "\n";
    return ok;
}

int tolerance_command(Args& args, Streams& io) {
    Project p = load_tested(args);
    const Mirror& m = p.mirror;
    char buf[240];
    std::snprintf(buf, sizeof buf,
                  "at %.0f nm a sphere is %s wave from the paraboloid at best focus\n",
                  p.wavelength, text::fixed(conic_error(m, 1) / (p.wavelength * 1e-6), 3).c_str());
    io.out << buf;
    double dk = conic_tolerance(m, rayleigh, p.wavelength);
    std::snprintf(buf, sizeof buf, "Rayleigh's quarter wave allows a conic from %s to %s\n",
                  text::fixed(m.conic - dk, 2).c_str(), text::fixed(m.conic + dk, 2).c_str());
    io.out << buf;
    io.out << (sphere_will_do(m, p.wavelength) ? "a sphere will do: polish it spherical and stop\n"
                                               : "a sphere will not do: it must be parabolised\n");
    text::Table t({"zone", "middle", "tolerance"});
    for (std::size_t i = 0; i < p.zones.size(); ++i) {
        double h = p.zones[i].centre();
        t.row({std::to_string(i + 1), text::fixed(h, 1),
               text::fixed(zone_tolerance(m, h, p.wavelength, p.source), 3)});
    }
    io.out << "each zone's reading may be off by, millimetres:\n" << t.str();
    return ok;
}

int worksheet_command(Args& args, Streams& io) {
    auto readings = args.whole("readings", 1, 9);
    auto night = args.option("night");
    bool csv = args.flag("csv");
    Project p = load_tested(args);
    int n = readings.value_or(3);
    io.out << (csv ? blank_readings(p, n, night ? *night : "")
                   : worksheet(p, n, night ? *night : ""));
    return ok;
}

int startest_command(Args& args, Streams& io) {
    auto waves = args.number("waves");
    auto measured = args.number("measured");
    bool as_json = args.flag("json");
    Project p = load(args);
    StarTest t = star_test(p.mirror, waves ? *waves : 8, p.wavelength);
    if (as_json) {
        json::Value v = document("startest");
        v.put("waves", t.waves)
            .put("rack", t.rack)
            .put("disc", t.disc)
            .put("rings", t.rings)
            .put("eyepiece", t.eyepiece)
            .put("power", t.power);
        if (measured) {
            v.put("signature", spherical_signature(p.mirror, *measured, p.wavelength));
        }
        io.out << v.str();
        return ok;
    }
    char buf[240];
    std::snprintf(buf, sizeof buf, "star test at %s nm, %s waves either side of focus\n",
                  text::fixed(p.wavelength, 0).c_str(), text::fixed(t.waves, 0).c_str());
    io.out << buf;
    std::snprintf(buf, sizeof buf, "rack the focuser %s mm in and %s mm out\n",
                  text::fixed(t.rack, 2).c_str(), text::fixed(t.rack, 2).c_str());
    io.out << buf;
    std::snprintf(buf, sizeof buf, "the disc is %s mm across at the focus, with %d rings\n",
                  text::fixed(t.disc, 2).c_str(), t.rings);
    io.out << buf;
    std::snprintf(buf, sizeof buf, "an eyepiece of about %s mm shows it best, %sx\n",
                  text::fixed(t.eyepiece, 0).c_str(), text::fixed(t.power, 0).c_str());
    io.out << buf;
    if (!measured) {
        return ok;
    }
    std::string sign = spherical_signature(p.mirror, *measured, p.wavelength);
    if (sign.empty()) {
        io.out << "a conic of " << text::fixed(*measured, 2)
               << " is within a quarter wave: the two sides should look alike\n";
        return ok;
    }
    io.out << "a conic of " << text::fixed(*measured, 2) << " is " << sign << "\n";
    return findings;
}

int astigmatism_command(Args& args, Streams& io) {
    auto difference = args.quantity("difference", units::Kind::length);
    auto turned = args.quantity("turned", units::Kind::length);
    bool as_json = args.flag("json");
    Project p = load(args);
    if (!difference) {
        throw UsageError("give the --difference in the null between the two diameters");
    }
    Astigmatism a = astigmatism(p.mirror, *difference, p.source, turned);
    double wave = p.wavelength * 1e-6;
    double tolerance = astigmatism_tolerance(p.mirror, p.wavelength);
    bool past = a.pv > rayleigh * wave;
    if (as_json) {
        json::Value v = document("astigmatism");
        v.put("difference", a.difference)
            .put("pv", a.pv / wave)
            .put("rms", a.rms / wave)
            .put("tolerance", tolerance);
        if (a.mirror) {
            v.put("mirror", *a.mirror).put("stand", *a.stand);
        }
        io.out << v.str();
        return past ? findings : ok;
    }
    char buf[240];
    std::snprintf(buf, sizeof buf,
                  "%s mm between the diameters at the centre of curvature, a %s source\n",
                  text::fixed(std::abs(a.difference), 2).c_str(),
                  p.source == foucault::Source::moving ? "moving" : "fixed");
    io.out << buf;
    std::snprintf(buf, sizeof buf,
                  "astigmatism of %s waves peak to valley, %s rms, at %s nm; a quarter wave is "
                  "%s mm\n",
                  text::fixed(a.pv / wave, 2).c_str(), text::fixed(a.rms / wave, 3).c_str(),
                  text::fixed(p.wavelength, 0).c_str(), text::fixed(tolerance, 2).c_str());
    io.out << buf;
    if (a.mirror) {
        std::snprintf(buf, sizeof buf,
                      "turned a quarter turn: the mirror's %s mm, the stand's %s mm\n",
                      text::fixed(std::abs(*a.mirror), 2).c_str(),
                      text::fixed(std::abs(*a.stand), 2).c_str());
        io.out << buf;
        if (std::abs(*a.mirror) >= std::abs(*a.stand)) {
            io.out << "most of it is the mirror's own";
            io.out << (astigmatism_pv(p.mirror, *a.mirror) > rayleigh * wave
                           ? ": work it out with long strokes across the low diameter\n"
                           : ", and within a quarter wave\n");
        } else {
            io.out << "most of it is the stand's or the tester's: look at the sling, the cell "
                      "and the eye before the glass\n";
        }
    } else if (past) {
        io.out << "past Rayleigh's quarter wave: read it again with the mirror turned a quarter "
                  "turn to see whose it is\n";
    } else {
        io.out << "within Rayleigh's quarter wave\n";
    }
    return past ? findings : ok;
}

}  // namespace cl::cli
