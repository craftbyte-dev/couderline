#include "couderline/grinding.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>

#include "couderline/error.hpp"

namespace cl {
namespace {

std::string plain(std::string_view s) {
    std::string out;
    for (char c : s) {
        if (c != '#' && c != ' ') {
            out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }
    return out;
}

/// The glass a wet of #80 takes off a six inch mirror, from which the others are scaled.
constexpr double eighty_on_six = 0.025;
constexpr double six_inch = 152.4;

}  // namespace

const std::vector<Grit>& grits() {
    static const std::vector<Grit> all = {
        {"60", 250}, {"80", 180}, {"120", 115}, {"220", 63}, {"320", 33},
        {"400", 23}, {"600", 14}, {"9um", 9},   {"5um", 5},  {"3um", 3},
    };
    return all;
}

const Grit& grit(std::string_view name) {
    std::string want = plain(name);
    if (want.ends_with("micron")) {
        want = want.substr(0, want.size() - 6) + "um";
    }
    for (const Grit& g : grits()) {
        if (g.name == want) {
            return g;
        }
    }
    std::string known;
    for (const Grit& g : grits()) {
        known += (known.empty() ? "" : ", ") + g.name;
    }
    throw InputError("no grit \"" + std::string(name) + "\"; there are " + known);
}

double rate(const Grit& g, double diameter) {
    if (!(diameter > 0)) {
        throw DesignError("a mirror to grind has a diameter");
    }
    double area = (diameter / six_inch) * (diameter / six_inch);
    // finer grains cut less each but there are far more of them working at once, so removal falls
    // more slowly than the grain's size: as its square root, which fits mirror makers' logs
    return eighty_on_six * std::sqrt(g.microns / 180) / area;
}

std::vector<Stage> schedule(const Mirror& m, double cut) {
    m.check();
    double sagitta = m.sagitta();
    if (cut < 0 || cut > sagitta * 1.05) {
        throw DesignError("the curve cut is between none and the sagitta");
    }
    double left = std::max(0.0, sagitta - cut);
    const auto& all = grits();
    // the coarsest grit worth starting on
    std::size_t first = left > 2.5 ? 0 : left > 0.4 ? 1 : 2;
    std::vector<Stage> out;
    for (std::size_t i = first; i < all.size(); ++i) {
        const Grit& g = all[i];
        double depth;
        std::string done;
        if (i == first) {
            depth = std::max(left, 3 * g.microns / 1000);
            done = "the sagitta reads within a tenth of a millimetre of the curve wanted";
        } else {
            depth = 3 * all[i - 1].microns / 1000;
            done = "under a loupe no pit of the last grit is left, edge to centre";
        }
        int wets = std::max(2, static_cast<int>(std::ceil(depth / rate(g, m.diameter))));
        out.push_back({g, depth, wets, done});
    }
    return out;
}

int total_wets(const std::vector<Stage>& stages) {
    int n = 0;
    for (const Stage& s : stages) {
        n += s.wets;
    }
    return n;
}

}  // namespace cl
