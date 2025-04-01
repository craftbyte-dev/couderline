#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/cli.hpp"
#include "couderline/foucault.hpp"
#include "couderline/mask.hpp"
#include "couderline/text.hpp"
#include "couderline/tolerance.hpp"
#include "couderline/units.hpp"

namespace cl::cli {

/// The screen and tester a command uses: the file's, changed by --zones, --hole, --source and
/// --wavelength.
void tester_options(Args& args, Project& p) {
    auto zones = args.number("zones");
    auto hole = args.quantity("hole", units::Kind::length);
    auto source = args.option("source");
    auto wavelength = args.quantity("wavelength", units::Kind::wavelength);
    if (zones || hole) {
        if (zones && (*zones != static_cast<int>(*zones))) {
            throw UsageError("--zones takes a whole number");
        }
        int n = zones ? static_cast<int>(*zones) : static_cast<int>(p.zones.size());
        p.zones = foucault::screen(p.mirror, n, hole ? *hole : 0);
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
    // the tester's options are taken as written and put back once the mirror is known, so their
    // checks see what was given
    auto zones = args.option("zones");
    auto hole = args.option("hole");
    auto source = args.option("source");
    auto wavelength = args.option("wavelength");
    std::vector<std::string> rest;
    if (zones)
        rest.insert(rest.end(), {"--zones", *zones});
    if (hole)
        rest.insert(rest.end(), {"--hole", *hole});
    if (source)
        rest.insert(rest.end(), {"--source", *source});
    if (wavelength)
        rest.insert(rest.end(), {"--wavelength", *wavelength});
    Project p = load(args);
    Args tester(rest);
    tester_options(tester, p);
    tester.finish(0, 0);

    auto readings = foucault::readings(p.mirror, p.zones, p.source);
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

}  // namespace cl::cli
