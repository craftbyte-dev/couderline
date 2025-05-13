#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/cli.hpp"
#include "couderline/error.hpp"
#include "couderline/mirror.hpp"
#include "couderline/text.hpp"
#include "couderline/units.hpp"

namespace cl::cli {

int convert_command(Args& args, Streams& io) {
    auto words = args.finish(3, 3);
    using units::Kind;
    // the kind both units belong to; a unit two kinds share, as F, goes with the other's
    const Kind kinds[] = {Kind::length, Kind::mass, Kind::angle, Kind::wavelength,
                          Kind::temperature};
    const Kind* found = nullptr;
    for (const Kind& k : kinds) {
        if (units::knows(words[1], k) && units::knows(words[2], k)) {
            found = &k;
            break;
        }
    }
    if (!found || words[1].empty()) {
        throw UsageError(words[1] + " and " + words[2] + " are not units of the same thing");
    }
    auto amount = text::number(words[0]);
    if (!amount) {
        throw UsageError("\"" + words[0] + "\" is not an amount");
    }
    double base = units::parse(words[0] + " " + words[1], *found);
    double v = units::express(base, words[2], *found);
    std::string shown = text::fixed(v, 6);
    while (shown.find('.') != std::string::npos && (shown.back() == '0' || shown.back() == '.')) {
        shown.pop_back();
    }
    io.out << words[0] << " " << words[1] << " is " << (shown == "-0" ? "0" : shown) << " "
           << words[2] << "\n";
    return ok;
}

int glasses_command(Args& args, Streams& io) {
    args.finish(0, 0);
    text::Table t({"glass", "g/cm3", "ppm/K", "mm2/s", "GPa", "Poisson", "J/gK"});
    for (const Glass& g : glasses()) {
        t.row({g.name, text::fixed(g.density, 2), text::fixed(g.expansion, 2),
               text::fixed(g.diffusivity, 2), text::fixed(g.modulus, 0), text::fixed(g.poisson, 2),
               text::fixed(g.heat, 2)});
    }
    io.out << t.str()
           << "density, expansion, thermal diffusivity, Young's modulus, Poisson's ratio and "
              "specific heat\n";
    return ok;
}

}  // namespace cl::cli
