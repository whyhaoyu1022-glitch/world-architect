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
