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
