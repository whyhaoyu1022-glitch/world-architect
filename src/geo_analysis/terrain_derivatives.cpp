#include "terrain_derivatives.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace world_architect::geo_analysis {
namespace {
constexpr double toDegrees = 180.0 / std::numbers::pi;
}

std::optional<TerrainDerivatives>
terrainDerivatives(MetricGrid grid, raster::GridCell cell,
                   const ElevationMeters &read) {
    const auto [columns, rows] = grid.size;
    const auto [x, y] = cell;
    const double dx = grid.columnSpacingMeters;
    const double dy = grid.rowSpacingMeters;
    if (!read || columns < 2 || rows < 2 || x < 0 || x >= columns || y < 0 ||
        y >= rows || !std::isfinite(dx) || dx <= 0 || !std::isfinite(dy) ||
        dy <= 0) {
        return std::nullopt;
    }
    const auto center = read(cell);
    if (!center || !std::isfinite(*center)) {
        return std::nullopt;
    }
    const int left = std::max(0, x - 1), right = std::min(columns - 1, x + 1);
    const int top = std::max(0, y - 1), bottom = std::min(rows - 1, y + 1);
    const auto west = x == left ? center : read({left, y});
    const auto east = x == right ? center : read({right, y});
    const auto north = y == top ? center : read({x, top});
    const auto south = y == bottom ? center : read({x, bottom});
    if (!west || !east || !north || !south) {
        return std::nullopt;
    }
    const double riseEast = (*east - *west) / dx / (right - left);
    const double riseNorth = (*north - *south) / dy / (bottom - top);
    if (!std::isfinite(riseEast) || !std::isfinite(riseNorth)) {
        return std::nullopt;
    }
    const double slope = std::atan(std::hypot(riseEast, riseNorth)) * toDegrees;
    if (riseEast == 0.0 && riseNorth == 0.0) {
        return TerrainDerivatives{slope, std::nullopt};
    }
    // Downhill azimuth, clockwise from grid north.
    double aspect = std::atan2(-riseEast, -riseNorth) * toDegrees;
    if (aspect < 0) {
        aspect += 360;
    }
    return TerrainDerivatives{slope, aspect >= 360 ? 0.0 : aspect};
}
} // namespace world_architect::geo_analysis
