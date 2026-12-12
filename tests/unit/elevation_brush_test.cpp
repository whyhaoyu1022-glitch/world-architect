#include "elevation_brush.h"

#include <catch2/catch_test_macros.hpp>

#include <array>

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
