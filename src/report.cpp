#include "couderline/report.hpp"

#include <cmath>
#include <cstdio>

#include "couderline/cell.hpp"
#include "couderline/coating.hpp"
#include "couderline/eyepiece.hpp"
#include "couderline/field.hpp"
#include "couderline/foucault.hpp"
#include "couderline/grinding.hpp"
#include "couderline/performance.hpp"
#include "couderline/text.hpp"
#include "couderline/thermal.hpp"
#include "couderline/tolerance.hpp"
#include "couderline/tube.hpp"
#include "couderline/units.hpp"

namespace cl {
namespace {

std::string f(const char* format, double a, double b = 0, double c = 0) {
    char buf[240];
    std::snprintf(buf, sizeof buf, format, a, b, c);
    return buf;
}

}  // namespace

std::string report(const Project& p) {
    const Mirror& m = p.mirror;
    m.check();
    std::string out = "# " + (p.name.empty() ? std::string("A telescope mirror") : p.name) + "\n\n";

    out += "## The mirror\n\n";
    out += f("%.1f mm at f/%.2f: a focal length of %.1f mm", m.diameter, m.focal_ratio(), m.focal);
    out += f(", a radius of curvature of %.1f mm, a conic of %.2f.\n", m.curvature(), m.conic);
    out += f("The sagitta is %.3f mm. A %.1f mm blank of ", m.sagitta(), m.blank_thickness());
    out += m.glass + f(" weighs %.2f kg, %.1f to 1.\n\n", m.weight(), m.aspect());

    out += "## Grinding\n\n| grit | takes off, mm | wets |\n|---|---|---|\n";
    auto stages = schedule(m);
    for (const Stage& s : stages) {
        out += "| #" + s.grit.name + f(" | %.3f | %.0f |\n", s.depth, s.wets);
    }
    out += f("\nAbout %.0f wets in all, %.1f hours.\n\n", total_wets(stages),
             total_wets(stages) * 5.0 / 60);

    out += "## Testing\n\n";
    if (sphere_will_do(m, p.wavelength)) {
        out += "A sphere is within a quarter wave of the figure: polish it spherical and stop.\n\n";
    } else {
        double dk = conic_tolerance(m, rayleigh, p.wavelength);
        out += f("A sphere is %.2f wave off; the conic must be held between %.2f and %.2f.\n\n",
                 conic_error(m, 1) / (p.wavelength * 1e-6), m.conic - dk, m.conic + dk);
    }
    out += "| zone | middle | reading | tolerance |\n|---|---|---|---|\n";
    auto expected = foucault::readings(m, p.zones, p.source);
    for (std::size_t i = 0; i < p.zones.size(); ++i) {
        double h = p.zones[i].centre();
        out += f("| %.0f | %.1f", static_cast<double>(i + 1), h) +
               f(" | %.3f | %.3f |\n", expected[i], zone_tolerance(m, h, p.wavelength, p.source));
    }
    out += std::string("\nReadings from zone 1, the source ") +
           (p.source == foucault::Source::moving ? "moving with the knife" : "fixed") + ".\n\n";

    double o = 0;
    if (p.telescope == Project::Telescope::newtonian) {
        Tube t = layout(m, p.tube);
        out += "## The tube\n\n";
        out += f("A tube %.1f mm inside and %.1f mm long. ", t.inside, t.length);
        out +=
            f("The diagonal's centre stands %.1f mm from the mirror and %.1f mm from the focus.\n",
              t.mirror_to_diagonal, t.throw_);
        out += f("A %.0f mm diagonal lights %.1f mm fully, set %.1f mm off the axis; ",
                 t.diagonal.minor, t.diagonal.field, t.diagonal.offset);
        out += f("it blocks %.0f%% of the aperture.\n\n", obstruction(m, t.diagonal) * 100);
        o = obstruction(m, t.diagonal);
    } else {
        out +=
            "## The secondary\n\nA Cassegrain primary: lay out its secondary with the cassegrain "
            "command.\n\n";
    }
    Cell c = cell_for(m);
    out += "## The cell and cooling\n\n" + c.reason + ".\n";
    Cooling cool = cooling(m, 10);
    out +=
        f("Ten degrees warm, it takes %.0f minutes in still air to come within half a degree.\n\n",
          cool.minutes);

    out += "## At the eyepiece\n\n| eyepiece | power | exit pupil |\n|---|---|---|\n";
    for (double e : suggested_set(m)) {
        View v = view(m, Eyepiece{e});
        out += f("| %.0f mm | %.0f | %.1f mm |\n", e, v.magnification, v.exit_pupil);
    }
    Performance s = performance(m, o, p.wavelength);
    const Coating& al = coating("aluminium");
    out += f("\nIt splits doubles to %.2f seconds of arc, shows stars to magnitude %.1f", s.dawes,
             s.limiting_magnitude);
    out += f(", and brings %.0f%% of the light to the eye. ", throughput(al, al, o) * 100);
    Field fl = field(m, p.wavelength);
    out += f("Coma leaves %.1f mm of the field sharp; collimate to %.2f mm.\n", fl.coma_free,
             collimation_tolerance(m, p.wavelength));
    return out;
}

}  // namespace cl
