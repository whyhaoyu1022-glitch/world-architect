#pragma once

#include "raster_grid.h"

#include <functional>
#include <variant>

namespace world_architect::raster {

enum class ElevationSampleError { outside, noData, readFailed };
using ElevationSample = std::variant<double, ElevationSampleError>;
using ElevationReader = std::function<ElevationSample(GridCell)>;
using TiledElevationReader = std::function<ElevationSample(TileLocation)>;

[[nodiscard]] ElevationSample
sampleNearestElevation(RasterSize size, const std::array<double, 6> &affine,
                       double x, double y, const ElevationReader &read);

[[nodiscard]] ElevationSample
sampleBilinearElevation(RasterSize size, const std::array<double, 6> &affine,
                        double x, double y, const ElevationReader &read);

[[nodiscard]] ElevationSample
sampleBilinearTiledElevation(RasterSize size, RasterSize tileSize,
                             const std::array<double, 6> &affine, double x,
                             double y, const TiledElevationReader &read);

} // namespace world_architect::raster
