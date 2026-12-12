#include "elevation_sampling.h"

namespace world_architect::raster {

ElevationSample sampleNearestElevation(RasterSize size,
                                       const std::array<double, 6> &affine,
                                       double x, double y,
                                       const ElevationReader &read) {
    const auto cell = locateRasterPixel(size, affine, x, y);
    if (!cell) {
        return ElevationSampleError::outside;
    }
    return read(*cell);
}

} // namespace world_architect::raster
