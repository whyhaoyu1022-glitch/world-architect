#include "elevation_grayscale.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <limits>

using namespace world_architect::rendering;

TEST_CASE("Elevation range maps minimum, midpoint and maximum to grayscale",
          "[elevation-grayscale]") {
    const std::array samples{-100.0, 0.0, 100.0, -9999.0, -200.0, 200.0};
    const auto image =
        renderElevationGrayscale({3, 2}, samples, {-100.0, 100.0}, -9999.0);
    REQUIRE_FALSE(image.isNull());
    CHECK(image.size() == QSize(3, 2));
    CHECK(image.pixel(0, 0) == qRgb(0, 0, 0));
    CHECK(image.pixel(1, 0) == qRgb(128, 128, 128));
    CHECK(image.pixel(2, 0) == qRgb(255, 255, 255));
    CHECK(image.pixel(0, 1) == qRgba(0, 0, 0, 0));
    CHECK(image.pixel(1, 1) == qRgb(0, 0, 0));
    CHECK(image.pixel(2, 1) == qRgb(255, 255, 255));
}

TEST_CASE("Flat elevation and unavailable values have explicit pixel results",
          "[elevation-grayscale]") {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const std::array samples{5.0, nan};
    const auto image = renderElevationGrayscale({2, 1}, samples, {5.0, 5.0});
    REQUIRE_FALSE(image.isNull());
    CHECK(image.pixel(0, 0) == qRgb(128, 128, 128));
    CHECK(qAlpha(image.pixel(1, 0)) == 0);
    CHECK(renderElevationGrayscale({3, 1}, samples, {0.0, 10.0}).isNull());
    CHECK(renderElevationGrayscale({2, 1}, samples, {10.0, 0.0}).isNull());
}
