#pragma once
#include "geographic_coordinate.h"
#include "planet_definition.h"

#include <optional>
#include <span>

namespace world_architect::vector {

[[nodiscard]] std::optional<double>
lengthMeters(const domain::PlanetDefinition &planet,
             std::span<const geo::GeographicCoordinate> vertices);

} // namespace world_architect::vector
