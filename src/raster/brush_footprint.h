#pragma once

#include "raster_grid.h"

#include <functional>

namespace world_architect::raster {

struct BrushFootprint {
    GridCell center;
    double radiusPixels;
};

using BrushVisitor = std::function<void(GridCell, double distancePixels)>;

void visitBrushCells(RasterSize size, BrushFootprint brush,
                     const BrushVisitor &visit);

} // namespace world_architect::raster
