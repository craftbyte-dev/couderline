#pragma once

#include <string>
#include <string_view>

namespace cl::units {

/// What a quantity measures, and so which units it may be written in.
enum class Kind { length, angle, wavelength, temperature, mass };

/// A quantity read into its base unit: millimetres for a length, radians for an angle, nanometres
/// for a wavelength, degrees Celsius for a temperature, kilograms for a mass. A bare number is
/// taken in the base unit, except for an angle, where it is degrees. Throws InputError naming the
/// text when it is neither a number nor a number with a unit of the kind.
double parse(std::string_view text, Kind kind);

/// Whether a unit is one a kind may be written in, as "in" for a length.
bool knows(std::string_view unit, Kind kind);

/// A quantity in its base unit, expressed in another unit of the same kind.
double express(double base, std::string_view unit, Kind kind);

/// Millimetres in an inch.
inline constexpr double inch = 25.4;

/// The radians in a second of arc.
inline constexpr double arcsecond = 3.14159265358979323846 / (180.0 * 3600.0);

/// How lengths for people are shown: in millimetres, or in inches for those who work in them.
enum class Lengths { millimetres, inches };

/// Shows lengths one way for as long as it lives, on this thread, then puts back the way they
/// were shown before. The command line makes one for a command given --inches.
class ShowLengths {
  public:
    explicit ShowLengths(Lengths how);
    ~ShowLengths();
    ShowLengths(const ShowLengths&) = delete;
    ShowLengths& operator=(const ShowLengths&) = delete;

  private:
    Lengths was_;
};

/// The way lengths are being shown.
Lengths shown_lengths();

/// A length for people: "152.4 mm" to a tenth, or "6.00 in" to a hundredth.
std::string mm(double value);

/// A small length in microns or nanometres, as a figure on glass is talked about.
std::string fine(double mm);

}  // namespace cl::units
