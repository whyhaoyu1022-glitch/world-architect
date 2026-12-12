#include "elevation_sampling.h"

#include <catch2/catch_test_macros.hpp>

#include <array>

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
