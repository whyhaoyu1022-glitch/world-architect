#include "elevation_brush.h"

#include <cmath>

namespace world_architect::raster {

std::vector<ElevationEdit> raiseElevation(RasterSize size, BrushFootprint brush,
                                          double strengthMeters,
                                          const BrushSamples &read) {
    std::vector<ElevationEdit> edits;
    if (!read || !std::isfinite(strengthMeters) || strengthMeters <= 0.0) {
        return edits;
    }
    visitBrushCells(size, brush, [&](GridCell cell, double distance) {
        const double weight = linearBrushWeight(distance, brush.radiusPixels);
        if (weight == 0.0) {
            return;
        }
        const auto before = read(cell);
        if (!before || !std::isfinite(*before)) {
            return;
        }
        const auto after = *before + weight * strengthMeters;
        if (std::isfinite(after) && after != *before) {
            edits.push_back({cell, *before, after});
        }
    });
    return edits;
}

} // namespace world_architect::raster
