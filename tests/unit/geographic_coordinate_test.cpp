#include "geographic_coordinate.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <utility>

using namespace world_architect::geo;

TEST_CASE("Longitudes wrap into the half-open interval and remain stable",
          "[longitude]") {
    const double beforeEast = std::nextafter(180.0, 0.0);
    const double afterWest = std::nextafter(-180.0, 0.0);
    const std::array cases{
        std::pair{180.0, -180.0},        std::pair{-180.0, -180.0},
        std::pair{540.0, -180.0},        std::pair{-540.0, -180.0},
        std::pair{-73.125, -73.125},     std::pair{-181.0, 179.0},
        std::pair{181.0, -179.0},        std::pair{beforeEast, beforeEast},
        std::pair{afterWest, afterWest}, std::pair{-0.0, 0.0},
    };
    for (const auto &[input, expected] : cases) {
        CAPTURE(input);
        const auto normalized = normalizeLongitude(input);
        REQUIRE(std::holds_alternative<double>(normalized));
        const auto value = std::get<double>(normalized);
        CHECK(value == expected);
        CHECK(value >= -180.0);
        CHECK(value < 180.0);
        CHECK(normalizeLongitude(value) == normalized);
    }
    CHECK_FALSE(std::signbit(std::get<double>(normalizeLongitude(-360.0))));
}

TEST_CASE("Latitude accepts both poles and preserves valid degrees",
          "[latitude]") {
    for (const double latitude : {-90.0, 90.0, 0.0, -35.123456789123}) {
        CAPTURE(latitude);
        const auto result = validateLatitude(latitude);
        REQUIRE(std::holds_alternative<double>(result));
        CHECK(std::get<double>(result) == latitude);
    }
}

TEST_CASE(
    "Latitude reports non-finite input separately from out-of-range degrees",
    "[latitude]") {
    const std::array cases{
        std::pair{std::nextafter(-90.0, -91.0),
                  CoordinateErrorCode::outOfRange},
        std::pair{std::nextafter(90.0, 91.0), CoordinateErrorCode::outOfRange},
        std::pair{std::numeric_limits<double>::infinity(),
                  CoordinateErrorCode::nonFinite},
        std::pair{-std::numeric_limits<double>::infinity(),
                  CoordinateErrorCode::nonFinite},
        std::pair{std::numeric_limits<double>::quiet_NaN(),
                  CoordinateErrorCode::nonFinite},
    };
    for (const auto &[input, code] : cases) {
        CAPTURE(input);
        const auto result = validateLatitude(input);
        REQUIRE(std::holds_alternative<CoordinateError>(result));
        CHECK(std::get<CoordinateError>(result).field ==
              CoordinateField::latitude);
        CHECK(std::get<CoordinateError>(result).code == code);
    }
}

TEST_CASE("Extreme finite and non-finite longitudes have defined outcomes",
          "[longitude]") {
    for (const double input : {std::numeric_limits<double>::max(),
                               std::numeric_limits<double>::lowest()}) {
        const auto result = normalizeLongitude(input);
        REQUIRE(std::holds_alternative<double>(result));
        const auto value = std::get<double>(result);
        CHECK(value >= -180.0);
        CHECK(value < 180.0);
        CHECK(normalizeLongitude(value) == result);
    }
    for (const double input : {std::numeric_limits<double>::infinity(),
                               -std::numeric_limits<double>::infinity(),
                               std::numeric_limits<double>::quiet_NaN()}) {
        const auto result = normalizeLongitude(input);
        REQUIRE(std::holds_alternative<CoordinateError>(result));
        CHECK(std::get<CoordinateError>(result).field ==
              CoordinateField::longitude);
        CHECK(std::get<CoordinateError>(result).code ==
              CoordinateErrorCode::nonFinite);
    }
}
