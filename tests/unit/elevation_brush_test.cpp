#include "elevation_brush.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>

using namespace world_architect::raster;

TEST_CASE("Raising records reversible deltas and leaves NoData intact",
          "[brush-raise]") {
    const std::array<std::optional<double>, 5> source{10.0, std::nullopt, 0.0,
                                                      -5.0, 12.0};
    const auto read = [&](GridCell cell) { return source.at(cell.column); };
    const auto edits = raiseElevation({5, 1}, {{2, 0}, 2.0}, 6.0, read);
    const std::vector<ElevationEdit> expected{{{2, 0}, 0.0, 6.0},
                                              {{3, 0}, -5.0, -2.0}};
    CHECK(edits == expected);
    CHECK_FALSE(source[1]);
    CHECK(source[2] == 0.0);
    CHECK(raiseElevation({5, 1}, {{2, 0}, 2.0}, -5.0, read).empty());
}

TEST_CASE("Lowering positive and negative terrain preserves the exterior",
          "[brush-lower]") {
    std::array<double, 6> pixels{7, 8, 2, -2, 6, 9};
    const auto edits =
        lowerElevation({6, 1}, {{2, 0}, 2}, 4,
                       [&](GridCell cell) { return pixels.at(cell.column); });
    REQUIRE(edits.size() == 3);
    for (const auto &edit : edits)
        pixels.at(edit.cell.column) = edit.after;
    const std::array<double, 6> expected{7, 6, -2, -4, 6, 9};
    CHECK(pixels == expected);
}

TEST_CASE("Flattening reaches the target with a linear shoulder",
          "[brush-flatten]") {
    const std::array<double, 5> pixels{1, -4, 0, 12, 5};
    const auto edits =
        flattenElevation({5, 1}, {{2, 0}, 2}, 8,
                         [&](GridCell cell) { return pixels.at(cell.column); });
    const std::vector<ElevationEdit> expected{
        {{1, 0}, -4, 2}, {{2, 0}, 0, 8}, {{3, 0}, 12, 10}};
    CHECK(edits == expected);
}

TEST_CASE("Smoothing clips at the edge and ignores missing neighbours",
          "[brush-smooth]") {
    const std::array<std::optional<double>, 9> pixels{
        2, 4, 6, 8, 20, 10, 12, 18, std::nullopt};
    const BrushSamples read = [&](GridCell cell) {
        REQUIRE(cell.column >= 0);
        REQUIRE(cell.column < 3);
        return pixels.at(cell.row * 3 + cell.column);
    };
    const auto edits = smoothElevation({3, 3}, {{1, 1}, 1}, read);
    REQUIRE(edits.size() == 1);
    CHECK(std::abs(edits.front().after - 10.0) < 1e-12);
    const auto corner = smoothElevation({3, 3}, {{0, 0}, 1}, read);
    REQUIRE(corner.size() == 1);
    CHECK(std::abs(corner.front().after - 8.5) < 1e-12);
    CHECK(smoothElevation({3, 3}, {{2, 2}, 1}, read).empty());
}
