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
std::vector<ElevationEdit> smoothElevation(RasterSize size,
                                           BrushFootprint brush,
                                           const BrushSamples &read) {
    return buildEdits(
        size, brush, read, [&](GridCell cell, double value, double weight) {
            double mean = value;
            int count = 1;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    const GridCell other{cell.column + dx, cell.row + dy};
                    if (other == cell || other.column < 0 || other.row < 0 ||
                        other.column >= size.columns ||
                        other.row >= size.rows) {
                        continue;
                    }
                    const auto sample = read(other);
                    if (sample && std::isfinite(*sample)) {
                        ++count;
                        mean = std::lerp(mean, *sample, 1.0 / count);
                    }
                }
            }
            return std::lerp(value, mean, weight);
        });
}
} // namespace world_architect::raster
