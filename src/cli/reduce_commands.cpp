#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/cli.hpp"
#include "couderline/error.hpp"
#include "couderline/readings.hpp"
#include "couderline/reduction.hpp"
#include "couderline/text.hpp"
#include "couderline/tolerance.hpp"

namespace cl::cli {
namespace {

/// A wavefront error as a fraction of a wave; finer than a hundredth no test can tell.
std::string waves(double w) {
    if (w < 0.01) {
        return "under 1/100";
    }
    char buf[40];
    std::snprintf(buf, sizeof buf, "1/%.1f", 1 / w);
    return buf;
}

void one(const Project& p, const foucault::Session& s, std::ostream& out) {
    foucault::Reduction r = foucault::reduce(p.mirror, p.zones, s.zeroed(), p.source, p.wavelength);
    Verdict v = judge(p.mirror, r, p.source);
    out << s.label << "\n";
    text::Table t({"zone", "middle", "measured", "ideal", "error", "tolerance", "spread"});
    for (std::size_t i = 0; i < r.zones.size(); ++i) {
        double h = r.zones[i].centre();
        bool out_ = false;
        for (int z : v.zones_out) {
            out_ = out_ || z == static_cast<int>(i + 1);
        }
        t.row({std::to_string(i + 1) + (out_ ? " out" : ""), text::fixed(h, 1),
               text::fixed(r.measured[i], 3), text::fixed(r.ideal[i], 3),
               text::fixed(r.error[i], 3),
               text::fixed(zone_tolerance(p.mirror, h, p.wavelength, p.source), 3),
               s.count[i] > 1 ? text::fixed(s.spread[i], 3) : ""});
    }
    out << t.str();
    char buf[240];
    std::snprintf(buf, sizeof buf,
                  "conic %s; wavefront %s wave peak to valley, %s rms, Strehl %s at %.0f nm\n",
                  text::fixed(r.conic, 2).c_str(), waves(r.pv).c_str(), waves(r.rms).c_str(),
                  text::fixed(r.strehl, 2).c_str(), p.wavelength);
    out << buf;
    std::snprintf(buf, sizeof buf, "Rayleigh's quarter wave %s, Marechal's fourteenth %s\n",
                  v.rayleigh ? "met" : "not met", v.marechal ? "met" : "not met");
    out << buf << v.advice << "\n";
}

}  // namespace

int reduce_command(Args& args, Streams& io) {
    auto session = args.option("session");
    bool all = args.flag("all");
    auto words = args.finish(2, 2);
    if (session && all) {
        throw UsageError("give --session or --all, not both");
    }
    Args mirror_args({words[0]});
    Project p = load(mirror_args);
    std::string sheet;
    try {
        sheet = read_file(words[1]);
        auto sessions = foucault::parse_readings(sheet, static_cast<int>(p.zones.size()));
        if (all) {
            text::Table t({"session", "conic", "pv", "rms", "strehl"});
            bool done = false;
            for (const auto& s : sessions) {
                auto r = foucault::reduce(p.mirror, p.zones, s.zeroed(), p.source, p.wavelength);
                t.row({s.label, text::fixed(r.conic, 2), waves(r.pv), waves(r.rms),
                       text::fixed(r.strehl, 2)});
                Verdict v = judge(p.mirror, r, p.source);
                done = v.rayleigh && v.marechal && v.zones_out.empty();
            }
            io.out << t.str();
            return done ? ok : findings;
        }
        const foucault::Session* pick = &sessions.back();
        if (session) {
            pick = nullptr;
            for (const auto& s : sessions) {
                if (s.label == *session) {
                    pick = &s;
                }
            }
            if (!pick) {
                throw UsageError("no session " + *session + " in " + words[1]);
            }
        }
        one(p, *pick, io.out);
        auto r = foucault::reduce(p.mirror, p.zones, pick->zeroed(), p.source, p.wavelength);
        Verdict v = judge(p.mirror, r, p.source);
        return v.rayleigh && v.marechal && v.zones_out.empty() ? ok : findings;
    } catch (const InputError& e) {
        throw e.from(words[1]);
    }
}

}  // namespace cl::cli
