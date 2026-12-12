#include "brush_footprint.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <limits>
#include <vector>

using namespace world_architect::raster;

TEST_CASE("The brush visits only the hand-listed pixel centers",
          "[brush-footprint]") {
    std::array<int, 15> samples{};
    std::vector<GridCell> cells;
    visitBrushCells({5, 3}, {{2, 1}, 1.0}, [&](GridCell cell, double) {
        cells.push_back(cell);
        ++samples.at(static_cast<std::size_t>(cell.row * 5 + cell.column));
    });
    const std::vector<GridCell> expected{
        {2, 0}, {1, 1}, {2, 1}, {3, 1}, {2, 2}};
    CHECK(cells == expected);
    const std::array<int, 15> painted{0, 0, 1, 0, 0, 0, 1, 1,
                                      1, 0, 0, 0, 1, 0, 0};
    CHECK(samples == painted);
}

TEST_CASE("Brush coverage clips to the raster and rejects invalid radii",
          "[brush-footprint]") {
    std::vector<GridCell> cells;
    const auto record = [&](GridCell cell, double) { cells.push_back(cell); };
    visitBrushCells({2, 3}, {{0, 0}, 1.5}, record);
    const std::vector<GridCell> expected{{0, 0}, {1, 0}, {0, 1}, {1, 1}};
    CHECK(cells == expected);
    cells.clear();
    visitBrushCells({2, 3}, {{-10, 0}, 1.5}, record);
    visitBrushCells({2, 3}, {{0, 0}, 0.0}, record);
    visitBrushCells({2, 3}, {{0, 0}, std::numeric_limits<double>::infinity()},
                    record);
    CHECK(cells.empty());
}

TEST_CASE(
    "Linear brush falloff has exact center, midpoint and boundary weights",
    "[brush-falloff]") {
    std::vector<double> weights;
    visitBrushCells({5, 1}, {{2, 0}, 2.0}, [&](GridCell, double distance) {
        weights.push_back(linearBrushWeight(distance, 2.0));
    });
    const std::vector<double> expected{0.0, 0.5, 1.0, 0.5, 0.0};
    CHECK(weights == expected);
    CHECK(linearBrushWeight(3.0, 2.0) == 0.0);
    CHECK(linearBrushWeight(0.0, 0.0) == 0.0);
    CHECK(linearBrushWeight(std::numeric_limits<double>::quiet_NaN(), 2.0) ==
          0.0);
}
