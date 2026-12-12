#include "elevation_brush.h"

#include <cmath>

namespace world_architect::raster {

namespace {
template <class Transform>
std::vector<ElevationEdit> buildEdits(RasterSize size, BrushFootprint brush,
                                      const BrushSamples &read,
                                      Transform transform) {
    std::vector<ElevationEdit> edits;
    if (!read) {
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
        const auto after = transform(cell, *before, weight);
        if (std::isfinite(after) && after != *before) {
            edits.push_back({cell, *before, after});
        }
    });
    return edits;
}

} // namespace
std::vector<ElevationEdit> raiseElevation(RasterSize size, BrushFootprint brush,
                                          double strengthMeters,
                                          const BrushSamples &read) {
    if (!std::isfinite(strengthMeters) || strengthMeters <= 0.0)
        return {};
    return buildEdits(size, brush, read,
                      [strengthMeters](GridCell, double value, double weight) {
                          return value + strengthMeters * weight;
                      });
}
std::vector<ElevationEdit> lowerElevation(RasterSize size, BrushFootprint brush,
                                          double strengthMeters,
                                          const BrushSamples &read) {
    if (!std::isfinite(strengthMeters) || strengthMeters <= 0.0)
        return {};
    return buildEdits(size, brush, read,
                      [strengthMeters](GridCell, double value, double weight) {
                          return value - strengthMeters * weight;
                      });
}

std::vector<ElevationEdit> flattenElevation(RasterSize size,
                                            BrushFootprint brush,
                                            double targetMeters,
                                            const BrushSamples &read) {
    if (!std::isfinite(targetMeters)) {
        return {};
    }
    return buildEdits(size, brush, read,
                      [targetMeters](GridCell, double value, double weight) {
                          return std::lerp(value, targetMeters, weight);
                      });
}
} // namespace world_architect::raster
