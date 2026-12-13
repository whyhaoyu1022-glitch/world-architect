#include "raster_tile_cache.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace world_architect::raster;

TEST_CASE(
    "Browsing tiles stays within the cache budget and evicted tiles reload",
    "[raster-tile-cache]") {
    constexpr auto budget = 4 * sizeof(double);
    RasterTileCache cache(budget);
    int reads = 0;
    const auto read = [&](GridCell index) {
        if (const auto *cached = cache.find(index)) {
            return *cached;
        }
        ++reads;
        const std::vector<double> values{double(index.column),
                                         double(index.row)};
        REQUIRE(cache.store(index, values));
        REQUIRE(cache.residentBytes() <= budget);
        return values;
    };

    const auto first = read({0, 0});
    const auto second = read({1, 0});
    CHECK(read({0, 0}) == first);
    CHECK(reads == 2);
    const auto third = read({2, 0});
    CHECK(cache.residentBytes() == budget);
    REQUIRE(cache.find({0, 0}));
    CHECK_FALSE(cache.find({1, 0}));
    CHECK(read({1, 0}) == second);
    CHECK(reads == 4);
    CHECK_FALSE(cache.find({2, 0}));
    CHECK(read({2, 0}) == third);
    CHECK(cache.residentBytes() == budget);
}

TEST_CASE("Cache replacement and oversized tiles preserve byte accounting",
          "[raster-tile-cache]") {
    RasterTileCache cache(2 * sizeof(double));
    REQUIRE(cache.store({0, 0}, {3.0, 4.0}));
    REQUIRE(cache.store({0, 0}, {6.0}));
    CHECK(cache.residentBytes() == sizeof(double));
    CHECK_FALSE(cache.store({1, 0}, {1.0, 2.0, 3.0}));
    CHECK_FALSE(cache.store({1, 0}, {}));
    CHECK(cache.residentBytes() == sizeof(double));
    const auto *retained = cache.find({0, 0});
    REQUIRE(retained);
    CHECK(*retained == std::vector<double>{6.0});
}
