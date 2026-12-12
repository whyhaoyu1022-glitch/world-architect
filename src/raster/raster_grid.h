#pragma once

#include <array>
#include <optional>

namespace world_architect::raster {

struct RasterSize {
    int columns;
    int rows;
};

struct GridCell {
    int column;
    int row;
    bool operator==(const GridCell &) const = default;
};

struct RasterPosition {
    double column;
    double row;
};

struct TileLocation {
    GridCell tile;
    GridCell withinTile;
    bool operator==(const TileLocation &) const = default;
};

// Affine coefficients use GDAL order. Supply x and y in the raster CRS.
[[nodiscard]] std::optional<RasterPosition>
locateRasterPosition(RasterSize size, const std::array<double, 6> &affine,
                     double x, double y);

[[nodiscard]] std::optional<GridCell>
locateRasterPixel(RasterSize size, const std::array<double, 6> &affine,
                  double x, double y);

[[nodiscard]] std::optional<TileLocation>
locateRasterTile(RasterSize raster, RasterSize tile, GridCell pixel);

} // namespace world_architect::raster
