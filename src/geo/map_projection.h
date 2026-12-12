#pragma once

#include "geographic_coordinate.h"
#include "projected_position.h"

namespace world_architect::geo {

enum class ProjectionError { invalidRadius, outsideDomain };

class SphericalEquirectangular {
  public:
    [[nodiscard]] static std::variant<SphericalEquirectangular, ProjectionError>
    create(double radiusMeters) noexcept;

    [[nodiscard]] ProjectedPosition
    project(const GeographicCoordinate &point) const noexcept;

  private:
    explicit SphericalEquirectangular(double radiusMeters) noexcept;
    double radiusMeters_;
};

} // namespace world_architect::geo
