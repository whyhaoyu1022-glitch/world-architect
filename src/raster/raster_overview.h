#pragma once

#include "raster_grid.h"

#include <span>

namespace world_architect::raster {

struct RasterOverview {
    int level;
    RasterSize size;
};

// Level zero is the full-resolution raster. Only listed overview levels exist.
[[nodiscard]] int
selectRasterOverview(RasterSize fullSize,
                     std::span<const RasterOverview> overviews,
                     double sourcePixelsPerDisplayPixel);

} // namespace world_architect::raster
