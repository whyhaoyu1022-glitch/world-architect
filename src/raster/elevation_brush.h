#pragma once

#include "brush_footprint.h"

#include <optional>
#include <vector>

namespace world_architect::raster {

struct ElevationEdit {
    GridCell cell;
    double before;
    double after;
    bool operator==(const ElevationEdit &) const = default;
};

using BrushSamples = std::function<std::optional<double>(GridCell)>;

[[nodiscard]] std::vector<ElevationEdit>
raiseElevation(RasterSize size, BrushFootprint brush, double strengthMeters,
               const BrushSamples &read);

[[nodiscard]] std::vector<ElevationEdit>
lowerElevation(RasterSize size, BrushFootprint brush, double strengthMeters,
               const BrushSamples &read);

[[nodiscard]] std::vector<ElevationEdit>
flattenElevation(RasterSize size, BrushFootprint brush, double targetMeters,
                 const BrushSamples &read);
[[nodiscard]] std::vector<ElevationEdit>
smoothElevation(RasterSize size, BrushFootprint brush,
                const BrushSamples &read);
} // namespace world_architect::raster
