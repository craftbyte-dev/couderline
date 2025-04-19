#include "couderline/worksheet.hpp"

#include <cstdio>

#include "couderline/error.hpp"
#include "couderline/foucault.hpp"
#include "couderline/text.hpp"
#include "couderline/tolerance.hpp"
#include "couderline/units.hpp"

namespace cl {
namespace {

void check(int readings) {
    if (readings < 1 || readings > 9) {
        throw DesignError("a zone is read one to nine times a night");
    }
}

}  // namespace

std::string worksheet(const Project& p, int readings, const std::string& night) {
    check(readings);
    const Mirror& m = p.mirror;
    std::string out = "# Foucault test" + (p.name.empty() ? std::string() : ", " + p.name) + "\n\n";
    char buf[240];
    std::snprintf(buf, sizeof buf,
                  "%s f/%s, a conic of %s. The source %s; readings in millimetres from zone 1.\n\n",
                  units::mm(m.diameter).c_str(), text::fixed(m.focal_ratio(), 2).c_str(),
                  text::fixed(m.conic, 2).c_str(),
                  p.source == foucault::Source::moving ? "moves with the knife" : "stands still");
    out += buf;
    out += "Night: " + (night.empty() ? std::string("____________") : night) +
           "    Air: ______    Mirror cooled for: ______\n\n";
    out += "| zone | middle | expected | tolerance |";
    for (int k = 1; k <= readings; ++k) {
        out += " reading " + std::to_string(k) + " |";
    }
    out += "\n|---|---|---|---|";
    for (int k = 0; k < readings; ++k) {
        out += "---|";
    }
    out += "\n";
    auto expected = foucault::readings(m, p.zones, p.source);
    for (std::size_t i = 0; i < p.zones.size(); ++i) {
        double h = p.zones[i].centre();
        std::snprintf(buf, sizeof buf, "| %zu | %s | %s | %s |", i + 1, text::fixed(h, 1).c_str(),
                      text::fixed(expected[i], 3).c_str(),
                      text::fixed(zone_tolerance(m, h, p.wavelength, p.source), 3).c_str());
        out += buf;
        for (int k = 0; k < readings; ++k) {
            out += "  |";
        }
        out += "\n";
    }
    out +=
        "\nNull zone 1 first and zero the gauge there. Read the zones out to the edge, then back,\n"
        "and let the mirror sit a minute between passes if the readings drift.\n";
    return out;
}

std::string blank_readings(const Project& p, int readings, const std::string& night) {
    check(readings);
    std::string out = "zone," + (night.empty() ? std::string("night") : night) + "\n";
    for (std::size_t i = 0; i < p.zones.size(); ++i) {
        for (int k = 0; k < readings; ++k) {
            out += std::to_string(i + 1) + ",\n";
        }
    }
    return out;
}

}  // namespace cl
