#include "raster_grid.h"

#include <catch2/catch_test_macros.hpp>

#include <limits>

using namespace world_architect::raster;

TEST_CASE("Geographic DEM controls map centers and half-open edges",
          "[raster-grid]") {
    constexpr RasterSize size{4, 3};
    constexpr std::array<double, 6> affine{12.0, 0.25, 0.0, 55.0, 0.0, -0.5};
    CHECK(locateRasterPixel(size, affine, 12.125, 54.75) == GridCell{0, 0});
    CHECK(locateRasterPixel(size, affine, 12.625, 54.75) == GridCell{2, 0});
    CHECK(locateRasterPixel(size, affine, 12.875, 53.75) == GridCell{3, 2});
    CHECK(locateRasterPixel(size, affine, 12.0, 55.0) == GridCell{0, 0});
    CHECK(locateRasterPixel(size, affine, 12.25, 54.5) == GridCell{1, 1});
    CHECK_FALSE(locateRasterPixel(size, affine, 13.0, 54.0));
    CHECK_FALSE(locateRasterPixel(size, affine, 12.5, 53.5));
    CHECK_FALSE(locateRasterPixel(size, affine, 11.99, 54.0));
    CHECK_FALSE(locateRasterPixel(size, affine, 12.0, 55.01));
}

TEST_CASE("Rotated affine grids and unusable inputs have stable lookup results",
          "[raster-grid]") {
    constexpr RasterSize size{4, 3};
    constexpr std::array<double, 6> rotated{100.0, 0.0, -2.0, 200.0, 4.0, 0.0};
    CHECK(locateRasterPixel(size, rotated, 97.0, 210.0) == GridCell{2, 1});
    CHECK_FALSE(locateRasterPixel(size, rotated, 94.0, 202.0));

    constexpr std::array<double, 6> singular{0.0, 1.0, 2.0, 0.0, 1.0, 2.0};
    CHECK_FALSE(locateRasterPixel(size, singular, 1.0, 1.0));
    CHECK_FALSE(locateRasterPixel({0, 3}, rotated, 100.0, 200.0));
    CHECK_FALSE(locateRasterPixel(
        size, rotated, std::numeric_limits<double>::quiet_NaN(), 0.0));
}

TEST_CASE("Adjacent raster pixels cross tile boundaries without gaps",
          "[raster-tiles]") {
    constexpr RasterSize raster{7, 5};
    constexpr RasterSize tile{3, 2};
    CHECK(locateRasterTile(raster, tile, {2, 1}) ==
          TileLocation{{0, 0}, {2, 1}});
    CHECK(locateRasterTile(raster, tile, {3, 1}) ==
          TileLocation{{1, 0}, {0, 1}});
    CHECK(locateRasterTile(raster, tile, {3, 2}) ==
          TileLocation{{1, 1}, {0, 0}});
    CHECK(locateRasterTile(raster, tile, {6, 4}) ==
          TileLocation{{2, 2}, {0, 0}});
    CHECK_FALSE(locateRasterTile(raster, tile, {7, 4}));
    CHECK_FALSE(locateRasterTile(raster, tile, {-1, 0}));
    CHECK_FALSE(locateRasterTile(raster, {3, 0}, {0, 0}));
}
