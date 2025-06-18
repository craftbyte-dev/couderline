#pragma once

#include "couderline/mirror.hpp"

namespace cl {

/// The vanes that hold a Newtonian's diagonal, and what they cost the image. Millimetres.
struct Spider {
    int vanes;
    double width;
    /// The vanes are bent in arcs, which spreads their diffraction round the star instead of
    /// into spikes.
    bool curved = false;
};

struct SpiderCost {
    /// The share of the aperture the vanes block, beyond the diagonal's own shadow.
    double blocked;
    /// The spikes a bright star shows: a vane each for an even count, which pair up, twice the
    /// vanes for an odd count; none for curved vanes.
    int spikes;
    /// The share of a star's light thrown into the spikes, all of them together: the blocked
    /// share of the light, diffracted out of the Airy pattern.
    double in_spikes;
    /// How far each spike reaches, in radii of the Airy disc: a vane of width w spreads its light
    /// over lambda / w where the aperture's disc is lambda / D, so D / w. The narrower the vane,
    /// the longer and fainter the spike.
    double spread;
};

/// The cost of a spider on a mirror with a central obstruction, a fraction of the aperture.
SpiderCost spider_cost(const Mirror& m, const Spider& s, double obstruction);

}  // namespace cl
