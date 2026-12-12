#include "terrain_derivatives.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>

using namespace world_architect;
using namespace world_architect::geo_analysis;

namespace {
constexpr MetricGrid grid{{3, 3}, 5, 10};
double plane(raster::GridCell cell) {
    const std::array<double, 9> samples{0, 3, 6, 8, 11, 14, 16, 19, 22};
    return samples.at(cell.row * 3 + cell.column);
}
double flat(raster::GridCell) { return -50; }
} // namespace

TEST_CASE("Slope in degrees includes edges of a non-square metric grid",
          "[terrain-slope]") {
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            const auto result = terrainDerivatives(grid, {col, row}, plane);
            REQUIRE(result);
            CHECK(std::abs(result->slopeDegrees - 45) < 1e-10);
            const auto level = terrainDerivatives(grid, {col, row}, flat);
            REQUIRE(level);
            CHECK(level->slopeDegrees == 0);
        }
    }
    CHECK_FALSE(terrainDerivatives(grid, {-1, 0}, plane));
    CHECK_FALSE(terrainDerivatives({{3, 3}, 0, 10}, {1, 1}, plane));
    const ElevationMeters hole =
        [](raster::GridCell cell) -> std::optional<double> {
        if (cell.column == 1 && cell.row == 1) {
            return std::nullopt;
        }
        return plane(cell);
    };
    CHECK_FALSE(terrainDerivatives(grid, {1, 1}, hole));
    CHECK_FALSE(terrainDerivatives(grid, {1, 0}, hole));
}

TEST_CASE("Aspect is clockwise downhill from north and undefined on flats",
          "[terrain-aspect]") {
    const auto level = terrainDerivatives(grid, {1, 1}, flat);
    REQUIRE(level);
    CHECK_FALSE(level->aspectDegrees);
    const auto diagonal = terrainDerivatives(grid, {0, 2}, plane);
    REQUIRE(diagonal);
    REQUIRE(diagonal->aspectDegrees);
    CHECK(std::abs(*diagonal->aspectDegrees - 323.130102354156) < 1e-10);
    const std::array<ElevationMeters, 4> slopes{
        [](raster::GridCell c) { return c.row; },
        [](raster::GridCell c) { return -c.column; },
        [](raster::GridCell c) { return -c.row; },
        [](raster::GridCell c) { return c.column; }};
    int expected = 0;
    for (const auto &read : slopes) {
        const auto cardinal = terrainDerivatives(grid, {1, 1}, read);
        REQUIRE(cardinal);
        REQUIRE(cardinal->aspectDegrees);
        CHECK(std::abs(*cardinal->aspectDegrees - expected) < 1e-10);
        expected += 90;
    }
}
