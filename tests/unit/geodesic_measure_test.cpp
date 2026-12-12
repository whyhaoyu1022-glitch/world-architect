#include "geodesic_measure.h"
#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <numbers>

using namespace world_architect;

namespace {
domain::PlanetDefinition sphere() {
    auto planet = domain::earthLikePlanet(QUuid::createUuid());
    planet.shape = domain::PlanetShape::sphere;
    planet.semiMajorAxisMeters = 1000000;
    planet.inverseFlattening = 0;
    planet.crsDefinition = QStringLiteral(
        "GEOGCRS[\"Test "
        "sphere\",DATUM[\"Sphere\",ELLIPSOID[\"Sphere\",1000000,0]],CS["
        "ellipsoidal,2],AXIS[\"latitude\",north],AXIS[\"longitude\",east],"
        "ANGLEUNIT[\"degree\",0.0174532925199433]]");
    return planet;
}
geo::GeographicCoordinate point(double x, double y) {
    return std::get<geo::GeographicCoordinate>(
        geo::GeographicCoordinate::create(x, y));
}
} // namespace

TEST_CASE(
    "Geodesic polyline uses the chosen planet and short antimeridian arcs",
    "[geodesic-length]") {
    const std::array arc{point(150, 0), point(-170, 0), point(-120, 0)};
    const auto length = vector::lengthMeters(sphere(), arc);
    REQUIRE(length);
    CHECK(std::abs(*length - 500000 * std::numbers::pi) < 1e-7);
    const std::array meridian{point(0, 0), point(0, 90)};
    const auto earth = domain::earthLikePlanet(QUuid::createUuid());
    const auto polar = vector::lengthMeters(earth, meridian);
    REQUIRE(polar);
    CHECK(std::abs(*polar - 10001965.729) < 0.001);
    CHECK_FALSE(vector::lengthMeters(earth, {}));
    auto invalid = sphere();
    invalid.semiMajorAxisMeters = -1;
    CHECK_FALSE(vector::lengthMeters(invalid, arc));
}
