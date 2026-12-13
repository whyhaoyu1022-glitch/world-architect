#include "elevation_sampling.h"

#include <algorithm>
#include <cmath>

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

ElevationSample sampleBilinearElevation(RasterSize size,
                                        const std::array<double, 6> &affine,
                                        double x, double y,
                                        const ElevationReader &read) {
    const auto position = locateRasterPosition(size, affine, x, y);
    if (!position) {
        return ElevationSampleError::outside;
    }

    const double column = std::clamp(position->column - 0.5, 0.0,
                                     static_cast<double>(size.columns - 1));
    const double row = std::clamp(position->row - 0.5, 0.0,
                                  static_cast<double>(size.rows - 1));
    const int left = static_cast<int>(column);
    const int top = static_cast<int>(row);
    const int right = std::min(left + 1, size.columns - 1);
    const int bottom = std::min(top + 1, size.rows - 1);
    const double weightX = column - left;
    const double weightY = row - top;

    const std::array<GridCell, 4> cells{
        {{left, top}, {right, top}, {left, bottom}, {right, bottom}}};
    const std::array weights{(1.0 - weightX) * (1.0 - weightY),
                             weightX * (1.0 - weightY),
                             (1.0 - weightX) * weightY, weightX * weightY};
    double elevation = 0.0;
    for (std::size_t index = 0; index < cells.size(); ++index) {
        if (weights[index] == 0.0) {
            continue;
        }
        const auto sample = read(cells[index]);
        if (const auto *error = std::get_if<ElevationSampleError>(&sample)) {
            return *error;
        }
        const double value = std::get<double>(sample);
        if (!std::isfinite(value)) {
            return ElevationSampleError::noData;
        }
        elevation += value * weights[index];
    }
    return elevation;
}

ElevationSample
sampleBilinearTiledElevation(RasterSize size, RasterSize tileSize,
                             const std::array<double, 6> &affine, double x,
                             double y, const TiledElevationReader &read) {
    return sampleBilinearElevation(
        size, affine, x, y, [&](GridCell cell) -> ElevationSample {
            if (const auto location = locateRasterTile(size, tileSize, cell)) {
                return read(*location);
            }
            return ElevationSampleError::readFailed;
        });
}

} // namespace world_architect::raster
