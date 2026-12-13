#pragma once

#include "raster_grid.h"

#include <functional>
#include <optional>

namespace world_architect::geo_analysis {

struct MetricGrid {
    raster::RasterSize size;
    double columnSpacingMeters;
    double rowSpacingMeters;
};

struct TerrainDerivatives {
    double slopeDegrees;
    std::optional<double> aspectDegrees;
};

using ElevationMeters = std::function<std::optional<double>(raster::GridCell)>;

[[nodiscard]] std::optional<TerrainDerivatives>
terrainDerivatives(MetricGrid grid, raster::GridCell cell,
                   const ElevationMeters &read);
} // namespace world_architect::geo_analysis
