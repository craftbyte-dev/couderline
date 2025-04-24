#pragma once

#include <vector>

#include "couderline/mirror.hpp"

namespace cl::foucault {

/// Where in its ring a zone is taken to be read: the middle of the ring, as most mirror makers
/// reduce, or the radius that halves the ring's area, as some programs do. The second stands out
/// from the first, most of all in the first zone, so readings measured from the first zone span a
/// little less. Readings must be reduced the way they were worked out, or a good mirror looks a
/// little under or overcorrected.
enum class ReadAt { middle, area };

/// One zone of a Couder screen: the ring between two radii that one pair of windows shows.
struct Zone {
    double inner;
    double outer;
    ReadAt at = ReadAt::middle;
    /// The radius the zone is taken to be read at.
    double centre() const;
};

/// A Couder screen of `count` zones, each of the same area, from a centre hole of radius `hole`
/// to the mirror's edge. Equal areas put more, narrower zones at the edge, where the paraboloid
/// departs most from the sphere. Throws DesignError for fewer than two zones or a hole past the
/// edge.
std::vector<Zone> screen(const Mirror& m, int count, double hole = 0, ReadAt at = ReadAt::middle);

/// How the light is set up: a source that moves with the knife, as on most testers, or a fixed
/// one, which doubles every reading.
enum class Source { moving, fixed };

/// How far behind the centre's centre of curvature the knife must stand to null a zone at
/// height `h` on a mirror figured to its conic, millimetres. A source moving with the knife nulls
/// a zone at the zone's own centre of curvature, where its normals cross the axis, h^2 / 2R out
/// on a paraboloid. A fixed source at the centre's centre of curvature is imaged as far again
/// beyond that, so it reads h^2 / R. A sphere reads nothing at every zone.
double reading(const Mirror& m, double h, Source source = Source::moving);

/// The reading every zone of a screen should give, measured from the first zone's, as a tester
/// is zeroed on it.
std::vector<double> readings(const Mirror& m, const std::vector<Zone>& zones,
                             Source source = Source::moving);

}  // namespace cl::foucault
