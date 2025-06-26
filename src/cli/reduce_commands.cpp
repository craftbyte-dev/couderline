#include <algorithm>
#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/cli.hpp"
#include "couderline/error.hpp"
#include "couderline/profile.hpp"
#include "couderline/progress.hpp"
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
    std::string give =
        r.conic_error >= 0.005 ? " give or take " + text::fixed(r.conic_error, 2) : "";
    std::snprintf(buf, sizeof buf,
                  "conic %s%s; wavefront %s wave peak to valley, %s rms, Strehl %s at %.0f nm\n",
                  text::fixed(r.conic, 2).c_str(), give.c_str(), waves(r.pv).c_str(),
                  waves(r.rms).c_str(), text::fixed(r.strehl, 2).c_str(), p.wavelength);
    out << buf;
    std::snprintf(buf, sizeof buf, "Rayleigh's quarter wave %s, Marechal's fourteenth %s\n",
                  v.rayleigh ? "met" : "not met", v.marechal ? "met" : "not met");
    out << buf << v.advice << "\n";
    std::string hint = source_hint(p.mirror, r, p.source);
    if (!hint.empty()) {
        out << hint << "\n";
    }
    // a zone whose readings wander by a third of its tolerance cannot be trusted to judge it by
    for (std::size_t i = 0; i < r.zones.size(); ++i) {
        double allowed = zone_tolerance(p.mirror, r.zones[i].centre(), p.wavelength, p.source);
        if (s.count[i] > 1 && s.spread[i] > allowed / 3) {
            std::snprintf(buf, sizeof buf,
                          "zone %zu's readings scatter by %s mm, a third of its tolerance or more: "
                          "read it again\n",
                          i + 1, text::fixed(s.spread[i], 3).c_str());
            out << buf;
        }
    }
}

}  // namespace

const foucault::Session& pick_session(const std::vector<foucault::Session>& sessions,
                                      const std::optional<std::string>& label,
                                      const std::string& sheet) {
    if (!label) {
        return sessions.back();
    }
    for (const auto& s : sessions) {
        if (s.label == *label) {
            return s;
        }
    }
    throw UsageError("no session " + *label + " in " + sheet);
}

int reduce_command(Args& args, Streams& io) {
    auto session = args.option("session");
    bool all = args.flag("all");
    bool as_json = args.flag("json");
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
            text::Table t({"session", "conic", "give or take", "pv", "rms", "strehl"});
            bool done = false;
            std::vector<Night> dated;
            for (const auto& s : sessions) {
                auto r = foucault::reduce(p.mirror, p.zones, s.zeroed(), p.source, p.wavelength);
                t.row({s.label, text::fixed(r.conic, 2), text::fixed(r.conic_error, 2), waves(r.pv),
                       waves(r.rms), text::fixed(r.strehl, 2)});
                Verdict v = judge(p.mirror, r, p.source);
                done = v.rayleigh && v.marechal && v.zones_out.empty();
                if (auto day = day_number(s.label)) {
                    dated.push_back({*day, r.conic});
                }
            }
            io.out << t.str();
            if (!done && dated.size() >= 2 && dated.size() == sessions.size()) {
                try {
                    Progress pr = progress(dated, p.mirror.conic);
                    if (pr.way == Progress::Way::closing && pr.arrives) {
                        io.out << "at the rate of the last two nights the conic arrives about "
                               << date_of(*pr.arrives) << "\n";
                    } else if (pr.way == Progress::Way::wandering) {
                        io.out << "the last night moved the conic away from the one wanted: "
                                  "check the strokes\n";
                    }
                } catch (const DesignError&) {
                    // nights out of order say nothing of progress
                }
            }
            return done ? ok : findings;
        }
        const foucault::Session* pick = &pick_session(sessions, session, words[1]);
        auto r = foucault::reduce(p.mirror, p.zones, pick->zeroed(), p.source, p.wavelength);
        Verdict v = judge(p.mirror, r, p.source);
        if (as_json) {
            json::Value zones = json::Value::array();
            for (std::size_t i = 0; i < r.zones.size(); ++i) {
                zones.add(json::Value::object()
                              .put("middle", r.zones[i].centre())
                              .put("measured", r.measured[i])
                              .put("ideal", r.ideal[i])
                              .put("error", r.error[i])
                              .put("surface", r.surface[i]));
            }
            json::Value out_zones = json::Value::array();
            for (int z : v.zones_out) {
                out_zones.add(z);
            }
            json::Value d = document("reduction");
            d.put("session", pick->label)
                .put("conic", r.conic)
                .put("conicError", r.conic_error)
                .put("pv", r.pv)
                .put("rms", r.rms)
                .put("strehl", r.strehl)
                .put("wavelength", r.wavelength)
                .put("rayleigh", v.rayleigh)
                .put("marechal", v.marechal)
                .put("zonesOut", out_zones)
                .put("advice", v.advice)
                .put("zones", zones);
            io.out << d.str();
        } else {
            one(p, *pick, io.out);
        }
        return v.rayleigh && v.marechal && v.zones_out.empty() ? ok : findings;
    } catch (const InputError& e) {
        throw e.from(words[1]);
    }
}

int profile_command(Args& args, Streams& io) {
    auto session = args.option("session");
    auto out = args.option("out");
    bool csv = args.flag("csv");
    auto words = args.finish(2, 2);
    Args mirror_args({words[0]});
    Project p = load(mirror_args);
    try {
        auto sessions =
            foucault::parse_readings(read_file(words[1]), static_cast<int>(p.zones.size()));
        const foucault::Session* pick = &pick_session(sessions, session, words[1]);
        auto r = foucault::reduce(p.mirror, p.zones, pick->zeroed(), p.source, p.wavelength);
        // a sixteenth of a wave on the surface, half of what Rayleigh allows it
        double limit = p.wavelength * 1e-6 / 16;
        auto high = foucault::high_zones(r, limit);
        if (csv) {
            io.out << foucault::profile_csv(r, p.wavelength, limit);
            if (out) {
                save(*out, foucault::profile_svg(r, p.mirror.radius()));
            }
            return high.empty() ? ok : findings;
        }
        text::Table t({"zone", "middle", "surface nm", ""});
        for (std::size_t i = 0; i < r.zones.size(); ++i) {
            bool is_high =
                std::find(high.begin(), high.end(), static_cast<int>(i + 1)) != high.end();
            t.row({std::to_string(i + 1), text::fixed(r.zones[i].centre(), 1),
                   text::fixed(r.surface[i] * 1e6, 0), is_high ? "high: work it" : ""});
        }
        io.out << pick->label << ": the surface above the figure wanted, after the best focus\n"
               << t.str();
        if (high.empty()) {
            io.out << "no zone stands high by a sixteenth of a wave\n";
        }
        if (out) {
            save(*out, foucault::profile_svg(r, p.mirror.radius()));
            io.out << "wrote " << *out << "\n";
        }
        return high.empty() ? ok : findings;
    } catch (const InputError& e) {
        throw e.from(words[1]);
    }
}

}  // namespace cl::cli
