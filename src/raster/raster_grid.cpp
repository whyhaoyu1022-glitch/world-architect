#include "raster_grid.h"

#include <algorithm>
#include <cmath>

namespace world_architect::raster {

std::optional<RasterPosition>
locateRasterPosition(RasterSize size, const std::array<double, 6> &affine,
                     double x, double y) {
    if (size.columns <= 0 || size.rows <= 0 || !std::isfinite(x) ||
        !std::isfinite(y) ||
        !std::ranges::all_of(affine, [](double coefficient) {
            return std::isfinite(coefficient);
        })) {
        return std::nullopt;
    }

    const auto [originX, columnX, rowX, originY, columnY, rowY] = affine;
    const double scale = std::max(
        {std::abs(columnX), std::abs(rowX), std::abs(columnY), std::abs(rowY)});
    if (scale == 0.0) {
        return std::nullopt;
    }
    const double a = columnX / scale;
    const double b = rowX / scale;
    const double d = columnY / scale;
    const double e = rowY / scale;
    const double determinant = a * e - b * d;
    if (determinant == 0.0) {
        return std::nullopt;
    }

    const double dx = (x - originX) / scale;
    const double dy = (y - originY) / scale;
    const double column = (e * dx - b * dy) / determinant;
    const double row = (a * dy - d * dx) / determinant;
    if (!(column >= 0.0 && column < size.columns && row >= 0.0 &&
          row < size.rows)) {
        return std::nullopt;
    }
    return RasterPosition{column, row};
}

std::optional<GridCell> locateRasterPixel(RasterSize size,
                                          const std::array<double, 6> &affine,
                                          double x, double y) {
    if (const auto position = locateRasterPosition(size, affine, x, y)) {
        // In coverage both indices are non-negative, so truncation equals
        // floor.
        return GridCell{static_cast<int>(position->column),
                        static_cast<int>(position->row)};
    }
    return std::nullopt;
}

std::optional<TileLocation> locateRasterTile(RasterSize raster, RasterSize tile,
                                             GridCell pixel) {
    if (tile.columns <= 0 || tile.rows <= 0 || pixel.column < 0 ||
        pixel.column >= raster.columns || pixel.row < 0 ||
        pixel.row >= raster.rows) {
        return std::nullopt;
    }
    return TileLocation{
        .tile = {pixel.column / tile.columns, pixel.row / tile.rows},
        .withinTile = {pixel.column % tile.columns, pixel.row % tile.rows},
    };
}

std::optional<TileRange> visibleRasterTiles(RasterSize raster, RasterSize tile,
                                            RasterViewport viewport) {
    const GridCell first{std::max(0, viewport.first.column),
                         std::max(0, viewport.first.row)};
    const GridCell pastEnd{std::min(raster.columns, viewport.pastEnd.column),
                           std::min(raster.rows, viewport.pastEnd.row)};
    if (first.column >= pastEnd.column || first.row >= pastEnd.row) {
        return std::nullopt;
    }
    const auto firstTile = locateRasterTile(raster, tile, first);
    const auto lastTile =
        locateRasterTile(raster, tile, {pastEnd.column - 1, pastEnd.row - 1});
    if (!firstTile || !lastTile) {
        return std::nullopt;
    }
    return TileRange{firstTile->tile, lastTile->tile};
}

} // namespace world_architect::raster
