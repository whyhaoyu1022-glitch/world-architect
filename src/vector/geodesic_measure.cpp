#include "geodesic_measure.h"

#include <geodesic.h>

#include <cmath>

namespace world_architect::vector {
namespace {
geod_geodesic ellipsoid(const domain::PlanetDefinition &planet) {
    geod_geodesic model{};
    const auto f = planet.shape == domain::PlanetShape::sphere
                       ? 0.0
                       : 1.0 / planet.inverseFlattening;
    geod_init(&model, planet.semiMajorAxisMeters, f);
    return model;
}
} // namespace

std::optional<double>
lengthMeters(const domain::PlanetDefinition &planet,
             std::span<const geo::GeographicCoordinate> vertices) {
    if (vertices.size() < 2 || domain::invalidPlanetField(planet)) {
        return std::nullopt;
    }
    const auto model = ellipsoid(planet);
    geod_polygon line{};
    geod_polygon_init(&line, 1);
    for (const auto &point : vertices) {
        geod_polygon_addpoint(&model, &line, point.latitudeDegrees(),
                              point.longitudeDegrees());
    }
    double length = 0;
    geod_polygon_compute(&model, &line, 0, 1, nullptr, &length);
    if (!std::isfinite(length)) {
        return std::nullopt;
    }
    return length;
}
std::optional<double>
areaSquareMeters(const domain::PlanetDefinition &planet,
                 std::span<const geo::GeographicCoordinate> ring) {
    if (ring.size() < 3 || domain::invalidPlanetField(planet)) {
        return std::nullopt;
    }
    const auto model = ellipsoid(planet);
    geod_polygon polygon{};
    geod_polygon_init(&polygon, 0);
    for (const auto &point : ring) {
        geod_polygon_addpoint(&model, &polygon, point.latitudeDegrees(),
                              point.longitudeDegrees());
    }
    double area = 0;
    geod_polygon_compute(&model, &polygon, 0, 1, &area, nullptr);
    if (!std::isfinite(area)) {
        return std::nullopt;
    }
    return std::abs(area);
}
} // namespace world_architect::vector
