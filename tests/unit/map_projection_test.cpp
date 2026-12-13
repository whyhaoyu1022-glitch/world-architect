#include "map_projection.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <utility>

using namespace world_architect::geo;

namespace {

GeographicCoordinate point(double longitude, double latitude) {
    const auto result = GeographicCoordinate::create(longitude, latitude);
    REQUIRE(std::holds_alternative<GeographicCoordinate>(result));
    return std::get<GeographicCoordinate>(result);
}

SphericalEquirectangular customSphere() {
    const auto projection = SphericalEquirectangular::create(2500000.0);
    REQUIRE(std::holds_alternative<SphericalEquirectangular>(projection));
    return std::get<SphericalEquirectangular>(projection);
}

} // namespace

TEST_CASE("Equatorial quarter turns use the specified spherical radius",
          "[eqc-forward]") {
    const auto projection = customSphere();
    // A 2,500,000 m sphere has quarter circumference 3,926,990.816987241 m.
    constexpr double quarterCircumference = 3926990.816987241;
    const auto east = projection.project(point(90.0, 0.0));
    CHECK_THAT(east.eastingMeters,
               Catch::Matchers::WithinAbs(quarterCircumference, 1e-6));
    CHECK(east.northingMeters == 0.0);
    const auto west = projection.project(point(-90.0, 0.0));
    CHECK_THAT(west.eastingMeters,
               Catch::Matchers::WithinAbs(-quarterCircumference, 1e-6));
    const auto north = projection.project(point(0.0, 90.0));
    CHECK(north.eastingMeters == 0.0);
    CHECK_THAT(north.northingMeters,
               Catch::Matchers::WithinAbs(quarterCircumference, 1e-6));
}

TEST_CASE("Unrepresentable or nonpositive map radii are rejected",
          "[eqc-forward]") {
    for (const double radius :
         {0.0, -1.0, std::numeric_limits<double>::infinity(),
          std::numeric_limits<double>::quiet_NaN(),
          std::numeric_limits<double>::max()}) {
        const auto result = SphericalEquirectangular::create(radius);
        REQUIRE(std::holds_alternative<ProjectionError>(result));
        CHECK(std::get<ProjectionError>(result) ==
              ProjectionError::invalidRadius);
    }
}

TEST_CASE("Inverse equirectangular preserves equator and antimeridian controls",
          "[eqc-inverse]") {
    const auto projection = customSphere();
    const auto known = projection.unproject({3926990.816987241, 0.0});
    REQUIRE(std::holds_alternative<GeographicCoordinate>(known));
    CHECK_THAT(std::get<GeographicCoordinate>(known).longitudeDegrees(),
               Catch::Matchers::WithinAbs(90.0, 1e-10));
    CHECK(std::get<GeographicCoordinate>(known).latitudeDegrees() == 0.0);
    const auto westEdge = projection.project(point(-180.0, 0.0));
    const auto eastEdge = projection.unproject({-westEdge.eastingMeters, 0.0});
    REQUIRE(std::holds_alternative<GeographicCoordinate>(eastEdge));
    CHECK(std::get<GeographicCoordinate>(eastEdge).longitudeDegrees() ==
          -180.0);
    const std::array controls{std::pair{0.0, 0.0}, std::pair{179.999999, 22.5},
                              std::pair{-179.999999, -22.5},
                              std::pair{-180.0, 90.0}};
    for (const auto &[longitude, latitude] : controls) {
        CAPTURE(longitude, latitude);
        const auto roundTrip = projection.unproject(
            projection.project(point(longitude, latitude)));
        REQUIRE(std::holds_alternative<GeographicCoordinate>(roundTrip));
        const auto &result = std::get<GeographicCoordinate>(roundTrip);
        CHECK_THAT(result.longitudeDegrees(),
                   Catch::Matchers::WithinAbs(longitude, 1e-10));
        CHECK_THAT(result.latitudeDegrees(),
                   Catch::Matchers::WithinAbs(latitude, 1e-10));
        CHECK_FALSE(result.elevationMeters().has_value());
    }
}

TEST_CASE(
    "Inverse equirectangular rejects coordinates outside its world extent",
    "[eqc-inverse]") {
    const auto projection = customSphere();
    const std::array positions{
        ProjectedPosition{8000000.0, 0.0}, ProjectedPosition{0.0, -4000000.0},
        ProjectedPosition{std::numeric_limits<double>::quiet_NaN(), 0.0}};
    for (const auto position : positions) {
        const auto result = projection.unproject(position);
        REQUIRE(std::holds_alternative<ProjectionError>(result));
        CHECK(std::get<ProjectionError>(result) ==
              ProjectionError::outsideDomain);
    }
}

TEST_CASE("Web Mercator projects known WGS 84 points in metres",
          "[web-mercator]") {
    const auto origin = projectWebMercator(point(0.0, 0.0));
    REQUIRE(std::holds_alternative<ProjectedPosition>(origin));
    CHECK(std::get<ProjectedPosition>(origin).eastingMeters == 0.0);
    CHECK(std::get<ProjectedPosition>(origin).northingMeters == 0.0);
    const auto example = projectWebMercator(point(12.0, 55.0));
    REQUIRE(std::holds_alternative<ProjectedPosition>(example));
    CHECK_THAT(std::get<ProjectedPosition>(example).eastingMeters,
               Catch::Matchers::WithinAbs(1335833.8895192828, 1e-5));
    CHECK_THAT(std::get<ProjectedPosition>(example).northingMeters,
               Catch::Matchers::WithinAbs(7361866.113051188, 1e-5));
}

TEST_CASE(
    "Web Mercator rejects poles and admits its square-map latitude boundaries",
    "[web-mercator]") {
    constexpr double edge = 85.0511287798066;
    constexpr double halfCircumference = 20037508.342789244;
    for (const auto sign : {-1.0, 1.0}) {
        const auto bound = projectWebMercator(point(0.0, sign * edge));
        REQUIRE(std::holds_alternative<ProjectedPosition>(bound));
        CHECK_THAT(std::get<ProjectedPosition>(bound).northingMeters,
                   Catch::Matchers::WithinAbs(sign * halfCircumference, 1e-5));
        for (const auto latitude :
             {sign * 90.0, sign * std::nextafter(edge, 90.0)}) {
            const auto result = projectWebMercator(point(0.0, latitude));
            REQUIRE(std::holds_alternative<ProjectionError>(result));
            CHECK(std::get<ProjectionError>(result) ==
                  ProjectionError::outsideDomain);
        }
    }
}
