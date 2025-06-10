#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "commands.hpp"
#include "couderline/check.hpp"
#include "couderline/cli.hpp"
#include "couderline/library.hpp"
#include "couderline/mirror.hpp"
#include "couderline/report.hpp"
#include "couderline/sag.hpp"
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

int sag_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto steps = args.whole("steps", 1, 200);
    Project p = load(args);
    const Mirror& m = p.mirror;
    auto rows = sag_table(m, steps.value_or(10));
    double best = best_sphere_curvature(m);
    // the wavelength is in nanometres and the surface in millimetres; the wavefront doubles it
    auto waves = [&](double mm) { return 2 * mm * 1e6 / p.wavelength; };
    if (as_json) {
        json::Value list = json::Value::array();
        for (const SagPoint& r : rows) {
            list.add(json::Value::object()
                         .put("r", r.r)
                         .put("surface", r.surface)
                         .put("sphere", r.sphere)
                         .put("departure", r.departure)
                         .put("fromBest", r.from_best));
        }
        json::Value v = document("sag");
        v.put("conic", m.conic).put("bestSphere", best).put("points", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"radius", "depth", "sphere", "departure nm", "from best nm", "waves"});
    const SagPoint* deepest = &rows.front();
    for (const SagPoint& r : rows) {
        if (std::abs(r.from_best) > std::abs(deepest->from_best)) {
            deepest = &r;
        }
        t.row({text::fixed(r.r, 1), text::fixed(r.surface, 4), text::fixed(r.sphere, 4),
               text::fixed(r.departure * 1e6, 1), text::fixed(r.from_best * 1e6, 1),
               text::fixed(waves(r.from_best), 3)});
    }
    auto& out = io.out;
    if (!p.name.empty()) {
        out << p.name << "\n";
    }
    out << t.str();
    char buf[240];
    std::snprintf(buf, sizeof buf,
                  "best sphere: radius of curvature %s, %s mm longer than the centre's\n",
                  units::mm(best).c_str(), text::fixed(best - m.curvature(), 3).c_str());
    out << buf;
    if (std::abs(deepest->from_best) > 0) {
        std::snprintf(
            buf, sizeof buf, "figuring from it takes off %s at most, at %s from the centre\n",
            units::fine(std::abs(deepest->from_best)).c_str(), units::mm(deepest->r).c_str());
        out << buf;
    } else {
        out << "the surface is the sphere: there is nothing to figure\n";
    }
    return ok;
}

int library_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto words = args.finish(1, 1);
    auto shelf = library(words.front());
    bool trouble = false;
    for (const Entry& e : shelf) {
        trouble = trouble || !e.project || e.warnings > 0;
    }
    if (as_json) {
        json::Value list = json::Value::array();
        for (const Entry& e : shelf) {
            json::Value item = json::Value::object();
            item.put("path", e.path);
            if (e.project) {
                const Mirror& m = e.project->mirror;
                item.put("name", e.project->name)
                    .put("diameter", m.diameter)
                    .put("focalRatio", m.focal_ratio())
                    .put("conic", m.conic)
                    .put("glass", m.glass)
                    .put("warnings", e.warnings)
                    .put("notes", e.notes);
            } else {
                item.put("error", e.error);
            }
            list.add(item);
        }
        json::Value v = document("library");
        v.put("mirrors", list);
        io.out << v.str();
        return trouble ? findings : ok;
    }
    if (shelf.empty()) {
        io.out << "no mirror files in " << words.front() << "\n";
        return ok;
    }
    text::Table t({"file", "mirror", "f/", "conic", "glass", "checked"});
    std::vector<std::string> errors;
    for (const Entry& e : shelf) {
        if (!e.project) {
            t.row({e.path, "", "", "", "", "cannot be read"});
            errors.push_back(e.path + ": " + e.error);
            continue;
        }
        const Mirror& m = e.project->mirror;
        std::string checked = e.warnings == 0 && e.notes == 0 ? "nothing to query" : "";
        if (e.warnings > 0) {
            checked = std::to_string(e.warnings) + (e.warnings == 1 ? " warning" : " warnings");
        }
        if (e.notes > 0) {
            checked += (checked.empty() ? "" : ", ") + std::to_string(e.notes) +
                       (e.notes == 1 ? " note" : " notes");
        }
        t.row({e.path, units::mm(m.diameter), text::fixed(m.focal_ratio(), 1),
               text::fixed(m.conic, 2), m.glass, checked});
    }
    io.out << t.str();
    for (const std::string& line : errors) {
        io.out << line << "\n";
    }
    return trouble ? findings : ok;
}

}  // namespace cl::cli
