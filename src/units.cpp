#include "couderline/units.hpp"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>

#include "couderline/error.hpp"

namespace cl::units {
namespace {

constexpr double pi = 3.14159265358979323846;

std::string lower(std::string_view s) {
    std::string out;
    for (char c : s) {
        if (c != ' ') {
            out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }
    return out;
}

/// The factor and offset that take a value in a unit to the base unit, if the unit is known.
struct Scale {
    double factor;
    double offset = 0;
};

std::optional<Scale> scale(std::string_view unit, Kind kind) {
    std::string u = lower(unit);
    switch (kind) {
        case Kind::length:
            if (u.empty() || u == "mm")
                return Scale{1};
            if (u == "um" || u == "micron" || u == "microns")
                return Scale{0.001};
            if (u == "nm")
                return Scale{1e-6};
            if (u == "cm")
                return Scale{10};
            if (u == "m")
                return Scale{1000};
            if (u == "in" || u == "inch" || u == "inches" || u == "\"")
                return Scale{inch};
            if (u == "ft" || u == "feet" || u == "foot" || u == "'")
                return Scale{12 * inch};
            return std::nullopt;
        case Kind::angle:
            if (u.empty() || u == "deg" || u == "degrees")
                return Scale{pi / 180};
            if (u == "rad" || u == "radians")
                return Scale{1};
            if (u == "arcmin" || u == "'")
                return Scale{pi / (180 * 60)};
            if (u == "arcsec" || u == "\"")
                return Scale{arcsecond};
            return std::nullopt;
        case Kind::wavelength:
            if (u.empty() || u == "nm")
                return Scale{1};
            if (u == "um" || u == "micron")
                return Scale{1000};
            return std::nullopt;
        case Kind::temperature:
            if (u.empty() || u == "c")
                return Scale{1};
            if (u == "f")
                return Scale{5.0 / 9.0, -32 * 5.0 / 9.0};
            return std::nullopt;
        case Kind::mass:
            if (u.empty() || u == "kg")
                return Scale{1};
            if (u == "g")
                return Scale{0.001};
            if (u == "lb" || u == "lbs")
                return Scale{0.45359237};
            if (u == "oz")
                return Scale{0.45359237 / 16};
            return std::nullopt;
    }
    return std::nullopt;
}

const char* name(Kind kind) {
    switch (kind) {
        case Kind::length:
            return "length";
        case Kind::angle:
            return "angle";
        case Kind::wavelength:
            return "wavelength";
        case Kind::temperature:
            return "temperature";
        case Kind::mass:
            return "mass";
    }
    return "quantity";
}

}  // namespace

double parse(std::string_view text, Kind kind) {
    std::size_t start = 0;
    while (start < text.size() && text[start] == ' ') {
        ++start;
    }
    std::size_t end = start;
    while (end < text.size() &&
           (std::isdigit(static_cast<unsigned char>(text[end])) || text[end] == '.' ||
            text[end] == '-' || text[end] == '+' || text[end] == 'e' || text[end] == 'E')) {
        // an e is an exponent only after a digit and before a digit or a sign
        if ((text[end] == 'e' || text[end] == 'E') &&
            (end + 1 >= text.size() || !(std::isdigit(static_cast<unsigned char>(text[end + 1])) ||
                                         text[end + 1] == '-' || text[end + 1] == '+'))) {
            break;
        }
        ++end;
    }
    // strtod rather than from_chars, which some standard libraries have only for integers
    std::string digits(text.substr(start, end - start));
    char* stop = nullptr;
    double value = digits.empty() ? 0 : std::strtod(digits.c_str(), &stop);
    bool whole = !digits.empty() && stop == digits.c_str() + digits.size();
    auto unit = scale(text.substr(end), kind);
    if (!whole || !unit || !std::isfinite(value)) {
        throw InputError("\"" + std::string(text) + "\" is not a " + name(kind));
    }
    return value * unit->factor + unit->offset;
}

bool knows(std::string_view unit, Kind kind) {
    return scale(unit, kind).has_value();
}

double express(double base, std::string_view unit, Kind kind) {
    auto s = scale(unit, kind);
    if (!s) {
        throw InputError("\"" + std::string(unit) + "\" is not a unit of " + name(kind));
    }
    return (base - s->offset) / s->factor;
}

namespace {
thread_local Lengths shown = Lengths::millimetres;
}

ShowLengths::ShowLengths(Lengths how) : was_(shown) {
    shown = how;
}
ShowLengths::~ShowLengths() {
    shown = was_;
}

Lengths shown_lengths() {
    return shown;
}

std::string mm(double value) {
    char buf[32];
    if (shown == Lengths::inches) {
        double in = value / 25.4;
        std::snprintf(buf, sizeof buf, "%.2f in", std::abs(in) < 0.005 ? 0.0 : in);
        return buf;
    }
    std::snprintf(buf, sizeof buf, "%.1f mm", std::abs(value) < 0.05 ? 0.0 : value);
    return buf;
}

std::string fine(double value_mm) {
    char buf[32];
    double nm = value_mm * 1e6;
    if (std::abs(nm) < 1000) {
        std::snprintf(buf, sizeof buf, "%.0f nm", nm);
    } else {
        std::snprintf(buf, sizeof buf, "%.2f um", nm / 1000);
    }
    return buf;
}

}  // namespace cl::units
