#include "geographic_coordinate.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <utility>

using namespace world_architect::geo;

TEST_CASE("A geographic coordinate preserves double precision and an explicit "
          "vertical datum",
          "[coordinate]") {
    constexpr double longitude = 151.1234567890123;
    constexpr double latitude = -33.9876543210987;
    constexpr double meters = -8.1234567890123;
    const auto created = GeographicCoordinate::create(longitude, latitude,
                                                      meters, "survey_zero");
    REQUIRE(std::holds_alternative<GeographicCoordinate>(created));
    const auto &coordinate = std::get<GeographicCoordinate>(created);
    CHECK(coordinate.longitudeDegrees() == longitude);
    CHECK(coordinate.latitudeDegrees() == latitude);
    CHECK(coordinate.elevationMeters() == meters);
    const auto elevation = coordinate.referencedElevation();
    REQUIRE(std::holds_alternative<ReferencedElevation>(elevation));
    CHECK(std::get<ReferencedElevation>(elevation).meters == meters);
    CHECK(std::get<ReferencedElevation>(elevation).verticalDatumId ==
          "survey_zero");
}

TEST_CASE(
    "Horizontal coordinates remain usable when height cannot be interpreted",
    "[coordinate]") {
    const auto horizontal = GeographicCoordinate::create(540.0, 90.0);
    REQUIRE(std::holds_alternative<GeographicCoordinate>(horizontal));
    const auto &coordinate = std::get<GeographicCoordinate>(horizontal);
    CHECK(coordinate.longitudeDegrees() == -180.0);
    CHECK(coordinate.latitudeDegrees() == 90.0);
    CHECK_FALSE(coordinate.elevationMeters().has_value());
    CHECK(std::get<CoordinateError>(coordinate.referencedElevation()) ==
          CoordinateError{CoordinateField::elevation,
                          CoordinateErrorCode::missingValue});

    for (const auto *datum : {"", " \t"}) {
        const auto unreferenced =
            GeographicCoordinate::create(0.0, 0.0, 0.0, datum);
        REQUIRE(std::holds_alternative<GeographicCoordinate>(unreferenced));
        const auto &point = std::get<GeographicCoordinate>(unreferenced);
        CHECK(point.elevationMeters() == 0.0);
        CHECK(std::get<CoordinateError>(point.referencedElevation()) ==
              CoordinateError{CoordinateField::verticalDatum,
                              CoordinateErrorCode::missingValue});
    }
}

TEST_CASE("Creating a coordinate reports the invalid input field",
          "[coordinate]") {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    CHECK(std::get<CoordinateError>(GeographicCoordinate::create(nan, 0.0)) ==
          CoordinateError{CoordinateField::longitude,
                          CoordinateErrorCode::nonFinite});
    CHECK(std::get<CoordinateError>(GeographicCoordinate::create(0.0, 91.0)) ==
          CoordinateError{CoordinateField::latitude,
                          CoordinateErrorCode::outOfRange});
    for (const double meters : {infinity, -infinity, nan}) {
        CHECK(std::get<CoordinateError>(
                  GeographicCoordinate::create(0.0, 0.0, meters)) ==
              CoordinateError{CoordinateField::elevation,
                              CoordinateErrorCode::nonFinite});
    }
}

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
