#pragma once

#include "geographic_coordinate.h"
#include "map_view_state.h"

#include <optional>

namespace world_architect::geo {

struct ViewportSize {
    double widthPixels;
    double heightPixels;
};

struct ViewportPoint {
    double xPixels;
    double yPixels;
};

// Positive screen offsets point right and down.
[[nodiscard]] std::optional<MapViewState>
panMapView(const MapViewState &view, double dragX, double dragY) noexcept;

[[nodiscard]] std::optional<GeographicCoordinate>
mapCoordinateAt(const MapViewState &view, ViewportSize viewport,
                ViewportPoint point);
[[nodiscard]] std::optional<MapViewState> zoomMapView(const MapViewState &view,
                                                      ViewportSize viewport,
                                                      ViewportPoint anchor,
                                                      double scaleFactor);

} // namespace world_architect::geo
