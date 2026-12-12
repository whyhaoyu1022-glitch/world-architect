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

TEST_CASE("Elevation details follow the actual winning source after fallback",
          "[elevation-query-details]") {
    const ElevationSourceDetails fine{
        "fine", "m", ElevationInterpolation::bilinear, "datum-A"};
    const ElevationSourceDetails coarse{
        "coarse", "ft_us", ElevationInterpolation::nearest, "datum-B"};
    const ElevationLayerStack stack({
        {80.0, [](double, double) -> ElevationSample { return 0.0; }, coarse},
        {2.0,
         [](double x, double) -> ElevationSample {
             if (x < 0) {
                 return ElevationSampleError::noData;
             }
             return 37.5;
         },
         fine},
    });
    const auto hit = stack.query(1, 0);
    REQUIRE(hit.source);
    CHECK(hit.sample == ElevationSample{37.5});
    CHECK(hit.source->layerId == "fine");
    CHECK(hit.resolutionMeters == 2.0);
    CHECK(hit.source->elevationUnit == "m");
    CHECK(hit.source->interpolation == ElevationInterpolation::bilinear);
    const auto fallback = stack.query(-1, 0);
    REQUIRE(fallback.source);
    CHECK(fallback.sample == ElevationSample{0.0});
    CHECK(fallback.source->layerId == "coarse");
    CHECK(fallback.resolutionMeters == 80.0);
    CHECK(fallback.source->elevationUnit == "ft_us");
    CHECK(fallback.source->verticalDatumId == "datum-B");
    CHECK(fallback.source->interpolation == ElevationInterpolation::nearest);
}

TEST_CASE("Query diagnostics distinguish outside, missing and failed reads",
          "[elevation-query-details]") {
    const ElevationSourceDetails info{"local", "m",
                                      ElevationInterpolation::nearest, "datum"};
    const ElevationLayerStack stack({
        {5.0,
         [](double x, double) -> ElevationSample {
             if (x < 0) {
                 return ElevationSampleError::outside;
             }
             if (x == 0) {
                 return ElevationSampleError::noData;
             }
             return ElevationSampleError::readFailed;
         },
         info},
    });
    const auto outside = stack.query(-1, 0);
    CHECK(outside.sample == ElevationSample{ElevationSampleError::outside});
    CHECK_FALSE(outside.source);
    CHECK_FALSE(outside.resolutionMeters);
    const auto missing = stack.query(0, 0);
    CHECK(missing.sample == ElevationSample{ElevationSampleError::noData});
    REQUIRE(missing.source);
    CHECK(missing.source->layerId == "local");
    CHECK(missing.resolutionMeters == 5.0);
    const auto failed = stack.query(1, 0);
    CHECK(failed.sample == ElevationSample{ElevationSampleError::readFailed});
    REQUIRE(failed.source);
    CHECK(failed.source->layerId == "local");
}
