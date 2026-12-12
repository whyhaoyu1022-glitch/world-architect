#include "coastline.h"
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>

using namespace world_architect;
using namespace world_architect::geo_analysis;

TEST_CASE("An island closes at the four hand-interpolated sea level crossings",
          "[coastline]") {
    int calls = 0;
    const auto lines =
        extractCoastlines({3, 3}, 10, [&](raster::GridCell cell) {
            ++calls;
            return cell.column == 1 && cell.row == 1 ? 13 : 9;
        });
    REQUIRE(lines);
    CHECK(calls == 9);
    REQUIRE(lines->size() == 1);
    const auto &island = lines->front();
    REQUIRE(island.size() == 5);
    CHECK(island.front() == island.back());
    const std::array<CoastPoint, 4> expected{
        {{0.25, 1}, {1, 0.25}, {1.75, 1}, {1, 1.75}}};
    for (auto p : expected) {
        CHECK(std::find(island.begin(), island.end(), p) != island.end());
    }
}

TEST_CASE("Open shores stop at missing cells and do not join across saddles",
          "[coastline]") {
    const auto split = extractCoastlines(
        {2, 5}, 0, [](raster::GridCell cell) -> std::optional<double> {
            if (cell.row == 2) {
                return std::nullopt;
            }
            return cell.column == 0 ? -1 : 1;
        });
    REQUIRE(split);
    REQUIRE(split->size() == 2);
    const Coastline upper{{0.5, 0}, {0.5, 1}}, lower{{0.5, 3}, {0.5, 4}};
    CHECK(split->front() == upper);
    CHECK(split->back() == lower);
    const auto saddle = extractCoastlines({2, 2}, 0, [](raster::GridCell cell) {
        return cell.column == cell.row ? 1 : -1;
    });
    REQUIRE(saddle);
    REQUIRE(saddle->size() == 2);
    const Coastline topLeft{{0.5, 0}, {0, 0.5}};
    CHECK(saddle->front() == topLeft);
    const auto equal = extractCoastlines(
        {2, 2}, 0, [](raster::GridCell cell) { return cell.column; });
    REQUIRE(equal);
    const Coastline boundary{{0, 0}, {0, 1}};
    REQUIRE(equal->size() == 1);
    CHECK(equal->front() == boundary);
}
