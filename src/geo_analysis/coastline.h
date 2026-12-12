#pragma once
#include "terrain_derivatives.h"

#include <vector>

namespace world_architect::geo_analysis {

struct CoastPoint {
    double column;
    double row;
    bool operator==(const CoastPoint &) const = default;
};

using Coastline = std::vector<CoastPoint>;

[[nodiscard]] std::optional<std::vector<Coastline>>
extractCoastlines(raster::RasterSize size, double seaLevelMeters,
                  const ElevationMeters &read);

} // namespace world_architect::geo_analysis
