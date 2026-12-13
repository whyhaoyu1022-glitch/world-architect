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

struct RasterViewport {
    GridCell first;
    GridCell pastEnd;
};

struct TileRange {
    GridCell first;
    GridCell last;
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

[[nodiscard]] std::optional<TileRange>
visibleRasterTiles(RasterSize raster, RasterSize tile, RasterViewport viewport);

template <typename ReadTile>
void readVisibleRasterTiles(RasterSize raster, RasterSize tile,
                            RasterViewport viewport, ReadTile &&readTile) {
    const auto range = visibleRasterTiles(raster, tile, viewport);
    if (!range) {
        return;
    }
    for (int row = range->first.row; row <= range->last.row; ++row) {
        for (int column = range->first.column; column <= range->last.column;
             ++column) {
            readTile(GridCell{column, row});
        }
    }
}

} // namespace world_architect::raster
