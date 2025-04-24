#include <cmath>
#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/cli.hpp"
#include "couderline/foucault.hpp"
#include "couderline/mask.hpp"
#include "couderline/ronchi.hpp"
#include "couderline/text.hpp"
#include "couderline/tolerance.hpp"
#include "couderline/units.hpp"
#include "couderline/worksheet.hpp"

namespace cl::cli {

/// The screen and tester a command uses: the file's, changed by --zones, --hole, --source and
/// --wavelength.
void tester_options(Args& args, Project& p) {
    auto zones = args.number("zones");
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
        if (zones && (*zones != static_cast<int>(*zones))) {
            throw UsageError("--zones takes a whole number");
        }
        int n = zones ? static_cast<int>(*zones) : static_cast<int>(p.zones.size());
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

int zones_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    // the tester's options are taken as written and put back once the mirror is known, so their
    // checks see what was given
    auto zones = args.option("zones");
    auto hole = args.option("hole");
    auto source = args.option("source");
    auto wavelength = args.option("wavelength");
    auto read_at = args.option("read-at");
    std::vector<std::string> rest;
    if (zones)
        rest.insert(rest.end(), {"--zones", *zones});
    if (hole)
        rest.insert(rest.end(), {"--hole", *hole});
    if (source)
        rest.insert(rest.end(), {"--source", *source});
    if (wavelength)
        rest.insert(rest.end(), {"--wavelength", *wavelength});
    if (read_at)
        rest.insert(rest.end(), {"--read-at", *read_at});
    Project p = load(args);
    Args tester(rest);
    tester_options(tester, p);
    tester.finish(0, 0);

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
    auto zones = args.option("zones");
    auto hole = args.option("hole");
    std::vector<std::string> rest;
    if (zones)
        rest.insert(rest.end(), {"--zones", *zones});
    if (hole)
        rest.insert(rest.end(), {"--hole", *hole});
    Project p = load(args);
    Args tester(rest);
    tester_options(tester, p);
    tester.finish(0, 0);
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
    auto pixels = args.number("pixels");
    Project p = load(args);
    if (!offset) {
        throw UsageError(
            "give the grating's --offset from the centre of curvature, as -6mm inside");
    }
    if (pixels && *pixels != static_cast<int>(*pixels)) {
        throw UsageError("--pixels takes a whole number");
    }
    ronchi::Grating g{lpi ? *lpi : 100, *offset};
    std::string svg = ronchi::svg(p.mirror, g, pixels ? static_cast<int>(*pixels) : 240);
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
    auto wavelength = args.quantity("wavelength", units::Kind::wavelength);
    Project p = load(args);
    if (wavelength) {
        p.wavelength = *wavelength;
    }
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
    auto readings = args.number("readings");
    auto night = args.option("night");
    bool csv = args.flag("csv");
    Project p = load(args);
    if (readings && *readings != static_cast<int>(*readings)) {
        throw UsageError("--readings takes a whole number");
    }
    int n = readings ? static_cast<int>(*readings) : 3;
    io.out << (csv ? blank_readings(p, n, night ? *night : "")
                   : worksheet(p, n, night ? *night : ""));
    return ok;
}

}  // namespace cl::cli
