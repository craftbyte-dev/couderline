#include "couderline/project.hpp"

#include <cmath>
#include <fstream>
#include <sstream>

#include "couderline/error.hpp"
#include "couderline/ini.hpp"
#include "couderline/text.hpp"
#include "couderline/units.hpp"

namespace cl {
namespace {

using units::Kind;

double quantity(const ini::Section& s, const std::string& key, Kind kind) {
    try {
        return units::parse(s.get(key), kind);
    } catch (const InputError& e) {
        throw InputError(key + ": " + e.detail(), s.line(key));
    }
}

double plain(const ini::Section& s, const std::string& key) {
    auto v = text::number(s.get(key));
    if (!v) {
        throw InputError(key + ": \"" + s.get(key) + "\" is not a number", s.line(key));
    }
    return *v;
}

void read_mirror(const ini::Section& s, Project& p) {
    s.only(
        {"name", "diameter", "focal", "focal ratio", "conic", "thickness", "glass", "telescope"});
    if (s.has("telescope")) {
        std::string t = text::lower(s.get("telescope"));
        if (t == "newtonian") {
            p.telescope = Project::Telescope::newtonian;
        } else if (t == "cassegrain") {
            p.telescope = Project::Telescope::cassegrain;
        } else {
            throw InputError("telescope: \"" + s.get("telescope") +
                                 "\" is not newtonian or "
                                 "cassegrain",
                             s.line("telescope"));
        }
    }
    if (!s.has("diameter")) {
        throw InputError("[mirror] needs a diameter", s.line());
    }
    p.mirror.diameter = quantity(s, "diameter", Kind::length);
    if (s.has("focal") == s.has("focal ratio")) {
        throw InputError("[mirror] gives the focal length or the focal ratio, one of them",
                         s.line());
    }
    p.mirror.focal = s.has("focal") ? quantity(s, "focal", Kind::length)
                                    : plain(s, "focal ratio") * p.mirror.diameter;
    if (s.has("conic")) {
        p.mirror.conic = plain(s, "conic");
    }
    if (s.has("thickness")) {
        p.mirror.thickness = quantity(s, "thickness", Kind::length);
    }
    if (s.has("glass")) {
        p.mirror.glass = text::lower(s.get("glass"));
    }
    p.name = s.get("name");
    try {
        p.mirror.check();
    } catch (const InputError& e) {
        throw InputError(e.detail(), s.line("glass"));
    } catch (const DesignError& e) {
        throw InputError(e.what(), s.line());
    }
}

void read_screen(const ini::Section& s, Project& p) {
    s.only({"zones", "hole", "edges", "read at"});
    foucault::ReadAt at = foucault::ReadAt::middle;
    if (s.has("read at")) {
        std::string v = text::lower(s.get("read at"));
        if (v == "area") {
            at = foucault::ReadAt::area;
        } else if (v != "middle") {
            throw InputError("read at: \"" + s.get("read at") + "\" is not middle or area",
                             s.line("read at"));
        }
    }
    try {
        if (s.has("edges")) {
            if (s.has("zones") || s.has("hole")) {
                throw InputError("give the edges, or the zones and a hole, not both",
                                 s.line("edges"));
            }
            std::vector<double> edges;
            for (const std::string& e : text::split(s.get("edges"), ',')) {
                edges.push_back(units::parse(e, Kind::length));
            }
            if (edges.size() < 3) {
                throw InputError("edges: three edges at least, for two zones", s.line("edges"));
            }
            p.zones.clear();
            for (std::size_t i = 1; i < edges.size(); ++i) {
                if (!(edges[i] > edges[i - 1]) || edges.front() < 0 ||
                    edges.back() > p.mirror.radius() + 1e-9) {
                    throw InputError(
                        "edges: the zones' edges run outwards from the centre to "
                        "the mirror's edge",
                        s.line("edges"));
                }
                p.zones.push_back({edges[i - 1], edges[i], at});
            }
            return;
        }
        double zones = s.has("zones") ? plain(s, "zones") : 6;
        if (zones != static_cast<int>(zones)) {
            throw InputError("zones: a whole number", s.line("zones"));
        }
        double hole = s.has("hole") ? quantity(s, "hole", Kind::length) : 0;
        p.zones = foucault::screen(p.mirror, static_cast<int>(zones), hole, at);
    } catch (const DesignError& e) {
        throw InputError(e.what(), s.line());
    }
}

void read_tester(const ini::Section& s, Project& p) {
    s.only({"source", "wavelength"});
    if (s.has("source")) {
        std::string v = text::lower(s.get("source"));
        if (v == "moving") {
            p.source = foucault::Source::moving;
        } else if (v == "fixed") {
            p.source = foucault::Source::fixed;
        } else {
            throw InputError("source: \"" + s.get("source") + "\" is not moving or fixed",
                             s.line("source"));
        }
    }
    if (s.has("wavelength")) {
        p.wavelength = quantity(s, "wavelength", Kind::wavelength);
        if (!(p.wavelength > 300 && p.wavelength < 1200)) {
            throw InputError("wavelength: one the eye or a camera sees", s.line("wavelength"));
        }
    }
}

void read_tube(const ini::Section& s, Project& p) {
    s.only({"focuser", "in travel", "wall", "cell", "field", "diagonal"});
    auto length = [&](const std::string& key, double& into) {
        if (s.has(key)) {
            into = quantity(s, key, Kind::length);
            if (into < 0) {
                throw InputError(key + ": a size of nothing or more", s.line(key));
            }
        }
    };
    length("focuser", p.tube.focuser);
    length("in travel", p.tube.in_travel);
    length("wall", p.tube.wall);
    length("cell", p.tube.cell);
    length("field", p.tube.field);
    if (s.has("diagonal")) {
        double d = 0;
        length("diagonal", d);
        p.diagonal = d;
    }
}

void read_balance(const ini::Section& s, Project& p) {
    for (const std::string& key : s.keys()) {
        std::string value = s.get(key);
        if (key == "heavier eyepiece") {
            p.heavier = quantity(s, key, Kind::mass);
            continue;
        }
        if (key == "friction") {
            p.friction = plain(s, key);
            if (!(p.friction > 0 && p.friction < 1)) {
                throw InputError("friction: a coefficient between nothing and one", s.line(key));
            }
            continue;
        }
        // "1.2 kg" or "1.2 kg at 40 mm"
        std::string lower = text::lower(value);
        std::size_t at = lower.find(" at ");
        double kg;
        double where = std::nan("");
        try {
            kg = units::parse(at == std::string::npos ? value : value.substr(0, at), Kind::mass);
            if (at != std::string::npos) {
                where = units::parse(value.substr(at + 4), Kind::length);
            }
        } catch (const InputError& e) {
            throw InputError(
                key + ": " + e.detail() + "; a part is written 1.2 kg or 1.2 kg at 40 mm",
                s.line(key));
        }
        bool usual = key == "cell" || key == "tube" || key == "focuser" || key == "finder" ||
                     key == "eyepiece" || key == "diagonal";
        if (!usual && std::isnan(where)) {
            throw InputError(key + ": say where it is, as " + value + " at 900 mm", s.line(key));
        }
        if (kg < 0) {
            throw InputError(key + ": a weight of nothing or more", s.line(key));
        }
        p.parts.push_back({key, kg, where});
    }
}

/// An eyepiece written "25 mm, 52 deg" with a stop or a Barlow after: "stop 21.6 mm", "barlow 2".
void read_eyepieces(const ini::Section& s, Project& p) {
    for (const std::string& key : s.keys()) {
        auto parts = text::split(s.get(key), ',');
        if (parts.empty()) {
            throw InputError(key + ": an eyepiece is written 25 mm, 52 deg", s.line(key));
        }
        Eyepiece e{0};
        try {
            e.focal = units::parse(parts[0], Kind::length);
            for (std::size_t i = 1; i < parts.size(); ++i) {
                std::string piece = text::lower(parts[i]);
                if (piece.starts_with("stop ")) {
                    e.field_stop = units::parse(piece.substr(5), Kind::length);
                } else if (piece.starts_with("barlow ")) {
                    auto x = text::number(piece.substr(7));
                    if (!x) {
                        throw InputError("\"" + parts[i] + "\" is not a Barlow's power");
                    }
                    e.barlow = *x;
                } else {
                    e.apparent =
                        units::express(units::parse(piece, Kind::angle), "deg", Kind::angle);
                }
            }
        } catch (const InputError& err) {
            throw InputError(key + ": " + err.detail() + "; an eyepiece is written 25 mm, 52 deg",
                             s.line(key));
        }
        if (!(e.focal > 0) || !(e.apparent > 0 && e.apparent < 130) || e.barlow < 1) {
            throw InputError(key +
                                 ": a focal length, an apparent field under 130 degrees, a "
                                 "Barlow of one or more",
                             s.line(key));
        }
        p.eyepieces.emplace_back(key, e);
    }
}

}  // namespace

std::vector<Part> placed_parts(const Project& p) {
    Tube t = layout(p.mirror, p.tube);
    double at_diagonal = p.tube.cell + t.mirror_to_diagonal;
    std::vector<Part> out = {
        {"mirror", p.mirror.weight(), p.tube.cell - p.mirror.blank_thickness() / 2}};
    for (Part part : p.parts) {
        if (std::isnan(part.at)) {
            if (part.name == "cell") {
                part.at = p.tube.cell / 2;
            } else if (part.name == "tube") {
                part.at = t.length / 2;
            } else if (part.name == "finder") {
                part.at = t.length - t.inside / 2;
            } else {
                part.at = at_diagonal;
            }
        }
        out.push_back(part);
    }
    return out;
}

Project parse_project(std::string_view text) {
    auto sections = ini::parse(text);
    Project p;
    const ini::Section* mirror = nullptr;
    for (const ini::Section& s : sections) {
        if (s.name() == "mirror") {
            if (mirror) {
                throw InputError("a second [mirror]", s.line());
            }
            mirror = &s;
        }
    }
    if (!mirror) {
        throw InputError("no [mirror] section", 1);
    }
    read_mirror(*mirror, p);
    p.zones = foucault::screen(p.mirror, 6);
    for (const ini::Section& s : sections) {
        if (s.name() == "mirror") {
            continue;
        } else if (s.name() == "screen") {
            read_screen(s, p);
        } else if (s.name() == "tester") {
            read_tester(s, p);
        } else if (s.name() == "tube") {
            read_tube(s, p);
        } else if (s.name() == "balance") {
            read_balance(s, p);
        } else if (s.name() == "eyepieces") {
            read_eyepieces(s, p);
        } else {
            throw InputError("[" + s.name() +
                                 "] is not a part of a mirror file, which has "
                                 "[mirror], [screen], [tester], [tube], [balance] and [eyepieces]",
                             s.line());
        }
    }
    return p;
}

std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw InputError("cannot read the file", 0, path);
    }
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

Project read_project(const std::string& path) {
    try {
        return parse_project(read_file(path));
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

}  // namespace cl
