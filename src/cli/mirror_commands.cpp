#include <cstdio>
#include <string>

#include "commands.hpp"
#include "couderline/check.hpp"
#include "couderline/cli.hpp"
#include "couderline/mirror.hpp"
#include "couderline/report.hpp"
#include "couderline/text.hpp"
#include "couderline/tolerance.hpp"
#include "couderline/units.hpp"

namespace cl::cli {

int mirror_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    Project p = load(args);
    const Mirror& m = p.mirror;
    if (as_json) {
        json::Value v = document("mirror");
        v.put("name", p.name)
            .put("diameter", m.diameter)
            .put("focal", m.focal)
            .put("focalRatio", m.focal_ratio())
            .put("curvature", m.curvature())
            .put("conic", m.conic)
            .put("sagitta", m.sagitta())
            .put("glass", m.glass)
            .put("thickness", m.blank_thickness())
            .put("weight", m.weight())
            .put("edgeDeparture", m.departure(m.radius()))
            .put("conicTolerance", conic_tolerance(m, rayleigh, p.wavelength))
            .put("sphereWillDo", sphere_will_do(m, p.wavelength));
        io.out << v.str();
        return ok;
    }
    auto& out = io.out;
    if (!p.name.empty()) {
        out << p.name << "\n";
    }
    char buf[200];
    std::snprintf(buf, sizeof buf, "%s f/%s, focal length %s, radius of curvature %s\n",
                  units::mm(m.diameter).c_str(), text::fixed(m.focal_ratio(), 2).c_str(),
                  units::mm(m.focal).c_str(), units::mm(m.curvature()).c_str());
    out << buf;
    std::snprintf(buf, sizeof buf, "sagitta %s mm: the depth grinding cuts at the centre\n",
                  text::fixed(m.sagitta(), 3).c_str());
    out << buf;
    std::snprintf(buf, sizeof buf, "%s blank %s thick, %s to 1, %s kg\n", m.glass.c_str(),
                  units::mm(m.blank_thickness()).c_str(), text::fixed(m.aspect(), 1).c_str(),
                  text::fixed(m.weight(), 2).c_str());
    out << buf;
    std::snprintf(buf, sizeof buf,
                  "a conic of %s departs %s from the sphere at the edge, %s from the best sphere\n",
                  text::fixed(m.conic, 2).c_str(), units::fine(m.departure(m.radius())).c_str(),
                  units::fine(m.best_sphere_departure()).c_str());
    out << buf;
    if (sphere_will_do(m, p.wavelength)) {
        out << "a sphere is within a quarter wave of it: no figuring is needed\n";
    } else {
        std::snprintf(buf, sizeof buf,
                      "the conic must be held within %s of %s for a quarter wave\n",
                      text::fixed(conic_tolerance(m, rayleigh, p.wavelength), 2).c_str(),
                      text::fixed(m.conic, 2).c_str());
        out << buf;
    }
    return ok;
}

int design_command(Args& args, Streams& io) {
    auto out = args.option("out");
    Project p = load(args);
    std::string text_ = report(p);
    if (!out) {
        io.out << text_;
        return ok;
    }
    save(*out, text_);
    io.out << "wrote " << *out << ": the design of " << (p.name.empty() ? "the mirror" : p.name)
           << "\n";
    return ok;
}

int check_command(Args& args, Streams& io) {
    bool strict = args.flag("strict");
    bool as_json = args.flag("json");
    Project p = load(args);
    auto found = check(p);
    if (as_json) {
        json::Value list = json::Value::array();
        bool warned = false;
        for (const Finding& f : found) {
            bool warn = f.level == Finding::Level::warning;
            warned = warned || warn;
            list.add(
                json::Value::object().put("level", warn ? "warning" : "note").put("what", f.what));
        }
        json::Value v = document("check");
        v.put("mirror", p.name).put("findings", list);
        io.out << v.str();
        return warned || (strict && !found.empty()) ? findings : ok;
    }
    if (found.empty()) {
        io.out << "nothing to query\n";
        return ok;
    }
    int code = ok;
    for (const Finding& f : found) {
        bool warn = f.level == Finding::Level::warning;
        io.out << (warn ? "warning: " : "note: ") << f.what << "\n";
        if (warn || strict) {
            code = findings;
        }
    }
    return code;
}

}  // namespace cl::cli
