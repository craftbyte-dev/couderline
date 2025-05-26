#pragma once

namespace cl {

/// The temperature, Celsius, at which air of a temperature and relative humidity (a percentage,
/// reckoned against water) is saturated: by Magnus's formula over water, or over ice where that
/// falls below freezing, where the frost point is what matters.
double dew_point(double air, double humidity);

/// The relative humidity, a percentage, of air at a temperature with a dew point: the inverse.
double humidity(double air, double dew);

/// How much colder than the air a surface runs on a clear night with nothing to warm it, kelvin:
/// one that sees the sky loses more by radiation than one deep in the tube.
inline constexpr double sees_the_sky = 3;
inline constexpr double in_the_tube = 1;

/// Heat lost from a small optic to still night air, by convection and radiation together,
/// watts a square metre a kelvin.
inline constexpr double surface_loss = 10;

/// The share of a strip heater's heat that reaches the glass it is wrapped round: most of it goes
/// into the cell and the air.
inline constexpr double strip_coupling = 0.1;

/// The watts a strip heater must give a surface of `area` square millimetres to hold it `margin`
/// kelvin above the dew point, when unheated it would run `chill` below the air. Nothing when
/// it stays clear of the dew point without help.
double heater_watts(double area, double air, double dew, double margin, double chill);

/// The area of a part to heat, square millimetres: both faces of a diagonal of a minor axis, or
/// the face of a round lens of a diameter.
double diagonal_area(double minor);
double lens_area(double diameter);

}  // namespace cl
