#include "map_projection.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <limits>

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
