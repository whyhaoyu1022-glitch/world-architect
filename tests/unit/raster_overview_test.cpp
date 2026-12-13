#include "raster_overview.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <limits>

using namespace world_architect::raster;

TEST_CASE("Display zoom selects the coarsest adequately sampled overview",
          "[raster-overview]") {
    constexpr RasterSize full{640, 320};
    constexpr std::array<RasterOverview, 3> levels{{
        {3, {80, 40}},
        {1, {320, 160}},
        {2, {160, 80}},
    }};
    CHECK(selectRasterOverview(full, levels, 0.5) == 0);
    CHECK(selectRasterOverview(full, levels, 1.999) == 0);
    CHECK(selectRasterOverview(full, levels, 2.0) == 1);
    CHECK(selectRasterOverview(full, levels, 3.999) == 1);
    CHECK(selectRasterOverview(full, levels, 4.0) == 2);
    CHECK(selectRasterOverview(full, levels, 8.0) == 3);
}

TEST_CASE("Missing and invalid levels have deterministic fallback",
          "[raster-overview]") {
    constexpr RasterSize full{640, 320};
    constexpr std::array<RasterOverview, 4> levels{{
        {3, {80, 40}},
        {1, {320, 160}},
        {5, {320, 160}},
        {4, {0, 40}},
    }};
    CHECK(selectRasterOverview(full, levels, 4.0) == 1);
    CHECK(selectRasterOverview(full, {}, 8.0) == 0);
    CHECK(selectRasterOverview(full, levels,
                               std::numeric_limits<double>::quiet_NaN()) == 0);
    constexpr std::array<RasterOverview, 1> unequal{{{1, {320, 80}}}};
    CHECK(selectRasterOverview(full, unequal, 2.0) == 0);
    CHECK(selectRasterOverview(full, unequal, 4.0) == 1);
}
