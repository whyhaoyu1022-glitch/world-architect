#include "brush_footprint.h"

#include <algorithm>
#include <cmath>

namespace world_architect::raster {

void visitBrushCells(RasterSize size, BrushFootprint brush,
                     const BrushVisitor &visit) {
    const double radius = brush.radiusPixels;
    if (size.columns <= 0 || size.rows <= 0 || !std::isfinite(radius) ||
        radius <= 0.0 || !visit) {
        return;
    }
    const auto first = [radius](int center, int limit) {
        return static_cast<int>(std::clamp(std::ceil(center - radius), 0.0,
                                           static_cast<double>(limit)));
    };
    const auto end = [radius](int center, int limit) {
        return static_cast<int>(std::clamp(std::floor(center + radius) + 1.0,
                                           0.0, static_cast<double>(limit)));
    };
    const auto left = first(brush.center.column, size.columns);
    const auto right = end(brush.center.column, size.columns);
    const auto top = first(brush.center.row, size.rows);
    const auto bottom = end(brush.center.row, size.rows);
    for (int row = top; row < bottom; ++row) {
        for (int column = left; column < right; ++column) {
            const auto distance =
                std::hypot(double(column) - brush.center.column,
                           double(row) - brush.center.row);
            if (distance <= radius) {
                visit({column, row}, distance);
            }
        }
    }
}

double linearBrushWeight(double distancePixels, double radiusPixels) {
    if (!std::isfinite(distancePixels) || distancePixels < 0.0 ||
        !std::isfinite(radiusPixels) || radiusPixels <= 0.0 ||
        distancePixels >= radiusPixels) {
        return 0.0;
    }
    return 1.0 - distancePixels / radiusPixels;
}

} // namespace world_architect::raster
