#include "elevation_layers.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace world_architect::raster;

TEST_CASE("Overlapping DEMs use the highest effective resolution and fall back "
          "on NoData",
          "[elevation-layer-priority]") {
    std::vector<int> reads;
    const ElevationLayerStack sources({
        {100.0,
         [&](double, double) -> ElevationSample {
             reads.push_back(100);
             return 50.0;
         }},
        {10.0,
         [&](double x, double) -> ElevationSample {
             reads.push_back(10);
             if (x == 1.0) {
                 return ElevationSampleError::noData;
             }
             return 15.0;
         }},
        {100.0,
         [&](double, double) -> ElevationSample {
             reads.push_back(101);
             return 55.0;
         }},
    });
    CHECK(sources.sample(0.0, 0.0) == ElevationSample{15.0});
    CHECK(reads == std::vector<int>{10});
    reads.clear();
    CHECK(sources.sample(1.0, 0.0) == ElevationSample{50.0});
    CHECK(reads == std::vector<int>{10, 100});
}

TEST_CASE("No data and source read failure remain distinct in layered queries",
          "[elevation-layer-priority]") {
    const ElevationLayerStack sources({
        {10.0,
         [](double, double) -> ElevationSample {
             return ElevationSampleError::noData;
         }},
        {20.0,
         [](double, double) -> ElevationSample {
             return ElevationSampleError::outside;
         }},
    });
    CHECK(sources.sample(0.0, 0.0) ==
          ElevationSample{ElevationSampleError::noData});
    const ElevationLayerStack failed({
        {10.0,
         [](double, double) -> ElevationSample {
             return ElevationSampleError::readFailed;
         }},
        {20.0, [](double, double) -> ElevationSample { return 50.0; }},
    });
    CHECK(failed.sample(0.0, 0.0) ==
          ElevationSample{ElevationSampleError::readFailed});
}
