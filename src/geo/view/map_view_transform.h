#pragma once

#include "map_view_state.h"

#include <optional>

namespace world_architect::geo {

// Positive screen offsets point right and down.
[[nodiscard]] std::optional<MapViewState>
panMapView(const MapViewState &view, double dragX, double dragY) noexcept;

} // namespace world_architect::geo
