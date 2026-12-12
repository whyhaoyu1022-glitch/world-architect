#include "map_view_transform.h"

#include "geographic_coordinate.h"

#include <algorithm>
#include <cmath>

namespace world_architect::geo {
namespace {

bool validView(const MapViewState &view) noexcept {
    return std::isfinite(view.centerLongitudeDegrees) &&
           std::holds_alternative<double>(
               validateLatitude(view.centerLatitudeDegrees)) &&
           std::isfinite(view.pixelsPerDegree) && view.pixelsPerDegree > 0.0;
}

} // namespace

std::optional<MapViewState> panMapView(const MapViewState &view, double dragX,
                                       double dragY) noexcept {
    if (!validView(view)) {
        return std::nullopt;
    }
    const auto longitude = normalizeLongitude(view.centerLongitudeDegrees -
                                              dragX / view.pixelsPerDegree);
    const double latitude =
        view.centerLatitudeDegrees + dragY / view.pixelsPerDegree;
    if (!std::holds_alternative<double>(longitude) ||
        !std::isfinite(latitude)) {
        return std::nullopt;
    }
    return MapViewState{std::get<double>(longitude),
                        std::clamp(latitude, -90.0, 90.0),
                        view.pixelsPerDegree};
}

} // namespace world_architect::geo
