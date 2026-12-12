#include "map_projection.h"

#include <cmath>
#include <numbers>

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

} // namespace world_architect::geo
