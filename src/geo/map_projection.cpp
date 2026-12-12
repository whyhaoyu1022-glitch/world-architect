#include "map_projection.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace world_architect::geo {
namespace {

constexpr double radiansPerDegree = std::numbers::pi / 180.0;

} // namespace

SphericalEquirectangular::SphericalEquirectangular(double radiusMeters) noexcept
    : radiusMeters_(radiusMeters) {}

std::variant<SphericalEquirectangular, ProjectionError>
SphericalEquirectangular::create(double radiusMeters) noexcept {
    if (!std::isfinite(radiusMeters) || radiusMeters <= 0.0 ||
        !std::isfinite(std::numbers::pi * radiusMeters)) {
        return ProjectionError::invalidRadius;
    }
    return SphericalEquirectangular(radiusMeters);
}

ProjectedPosition SphericalEquirectangular::project(
    const GeographicCoordinate &point) const noexcept {
    return {radiusMeters_ * (point.longitudeDegrees() * radiansPerDegree),
            radiusMeters_ * (point.latitudeDegrees() * radiansPerDegree)};
}

std::variant<GeographicCoordinate, ProjectionError>
SphericalEquirectangular::unproject(ProjectedPosition position) const {
    constexpr double degreesPerRadian = 180.0 / std::numbers::pi;
    const double limitEast = radiusMeters_ * std::numbers::pi;
    const double limitNorth = radiusMeters_ * (std::numbers::pi / 2.0);
    if (!std::isfinite(position.eastingMeters) ||
        !std::isfinite(position.northingMeters) ||
        std::abs(position.eastingMeters) > limitEast ||
        std::abs(position.northingMeters) > limitNorth) {
        return ProjectionError::outsideDomain;
    }

    // Bound the converted degrees for roundoff at the poles and map edges.
    const auto longitude =
        std::abs(position.eastingMeters) == limitEast
            ? -180.0
            : std::clamp((position.eastingMeters / radiusMeters_) *
                             degreesPerRadian,
                         -180.0, 180.0);
    const auto latitude =
        std::clamp((position.northingMeters / radiusMeters_) * degreesPerRadian,
                   -90.0, 90.0);
    auto point = GeographicCoordinate::create(longitude, latitude);
    if (auto *coordinate = std::get_if<GeographicCoordinate>(&point)) {
        return std::move(*coordinate);
    }
    return ProjectionError::outsideDomain;
}

} // namespace world_architect::geo
