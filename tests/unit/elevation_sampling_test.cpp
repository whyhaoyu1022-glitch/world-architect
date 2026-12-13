#include "elevation_sampling.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <vector>

using namespace world_architect::raster;

TEST_CASE("Nearest DEM samples match the five independent control points",
          "[elevation-nearest]") {
    constexpr RasterSize size{4, 3};
    constexpr std::array<double, 6> affine{12.0, 0.25, 0.0, 55.0, 0.0, -0.5};
    constexpr std::array<double, 12> tiles{
        100.0, 125.0, 0.0,   -9999.0, 150.0, 175.0,
        200.0, 225.0, -20.0, -10.0,   10.0,  20.0,
    };
    int reads = 0;
    const ElevationReader reader = [&tiles,
                                    &reads](GridCell cell) -> ElevationSample {
        ++reads;
        const double value =
            tiles.at(static_cast<std::size_t>(cell.row * 4 + cell.column));
        if (value == -9999.0) {
            return ElevationSampleError::noData;
        }
        return value;
    };
    const auto check = [&](double longitude, double latitude,
                           const ElevationSample &expected) {
        CHECK(sampleNearestElevation(size, affine, longitude, latitude,
                                     reader) == expected);
    };
    check(12.125, 54.75, 100.0);
    check(12.625, 54.75, 0.0);
    check(12.875, 54.75, ElevationSampleError::noData);
    check(12.375, 54.25, 175.0);
    check(12.875, 53.75, 20.0);
    CHECK(reads == 5);
    check(13.0, 55.0, ElevationSampleError::outside);
    CHECK(reads == 5);
}

TEST_CASE("Bilinear elevation matches an independent plane and clamps edges",
          "[elevation-bilinear]") {
    constexpr RasterSize size{2, 2};
    constexpr std::array<double, 6> affine{10.0, 2.0, 0.0, 20.0, 0.0, -2.0};
    const ElevationReader plane = [](GridCell cell) {
        return ElevationSample{10.0 * cell.column + 20.0 * cell.row};
    };
    CHECK(sampleBilinearElevation(size, affine, 12.0, 18.0, plane) ==
          ElevationSample{15.0});
    CHECK(sampleBilinearElevation(size, affine, 11.5, 17.5, plane) ==
          ElevationSample{17.5});
    CHECK(sampleBilinearElevation(size, affine, 10.0, 20.0, plane) ==
          ElevationSample{0.0});
    CHECK(sampleBilinearElevation(size, affine, 13.75, 16.25, plane) ==
          ElevationSample{30.0});
    CHECK(sampleBilinearElevation(size, affine, 14.0, 19.0, plane) ==
          ElevationSample{ElevationSampleError::outside});
}

TEST_CASE("Bilinear elevation never treats missing neighbors as zero",
          "[elevation-bilinear]") {
    constexpr RasterSize size{2, 2};
    constexpr std::array<double, 6> affine{0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
    int reads = 0;
    const ElevationReader missing = [&reads](GridCell cell) -> ElevationSample {
        ++reads;
        if (cell == GridCell{0, 0}) {
            return 60.0;
        }
        return ElevationSampleError::noData;
    };
    CHECK(sampleBilinearElevation(size, affine, 0.5, 0.5, missing) ==
          ElevationSample{60.0});
    CHECK(reads == 1);
    CHECK(sampleBilinearElevation(size, affine, 1.0, 1.0, missing) ==
          ElevationSample{ElevationSampleError::noData});
}

TEST_CASE("Bilinear sampling across tile boundaries matches untiled data",
          "[elevation-cross-tile]") {
    constexpr RasterSize size{4, 4};
    constexpr RasterSize tiles{2, 2};
    constexpr std::array<double, 6> affine{0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
    constexpr std::array<double, 16> contiguous{
        0.0,   1.0,   2.0,   3.0,   100.0, 101.0, 102.0, 103.0,
        200.0, 201.0, 202.0, 203.0, 300.0, 301.0, 302.0, 303.0};
    constexpr std::array<std::array<double, 4>, 4> blocks{{
        {0.0, 1.0, 100.0, 101.0},
        {2.0, 3.0, 102.0, 103.0},
        {200.0, 201.0, 300.0, 301.0},
        {202.0, 203.0, 302.0, 303.0},
    }};
    std::vector<GridCell> reads;
    const TiledElevationReader tiled =
        [&](TileLocation location) -> ElevationSample {
        reads.push_back(location.tile);
        const auto &tile = blocks.at(static_cast<std::size_t>(
            location.tile.row * 2 + location.tile.column));
        return tile.at(static_cast<std::size_t>(location.withinTile.row * 2 +
                                                location.withinTile.column));
    };
    const ElevationReader untiled =
        [&contiguous](GridCell cell) -> ElevationSample {
        return contiguous.at(
            static_cast<std::size_t>(cell.row * 4 + cell.column));
    };
    const auto crossTile =
        sampleBilinearTiledElevation(size, tiles, affine, 2.0, 2.0, tiled);
    CHECK(crossTile ==
          sampleBilinearElevation(size, affine, 2.0, 2.0, untiled));
    CHECK(crossTile == ElevationSample{151.5});
    const std::vector<GridCell> expectedReads{{0, 0}, {1, 0}, {0, 1}, {1, 1}};
    CHECK(reads == expectedReads);
    CHECK(sampleBilinearTiledElevation(size, {0, 2}, affine, 2.0, 2.0, tiled) ==
          ElevationSample{ElevationSampleError::readFailed});
}
