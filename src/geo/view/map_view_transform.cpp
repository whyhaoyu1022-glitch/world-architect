#include "map_view_transform.h"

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

std::optional<GeographicCoordinate> mapCoordinateAt(const MapViewState &view,
                                                    ViewportSize viewport,
                                                    ViewportPoint point) {
    if (!validView(view) || !std::isfinite(viewport.widthPixels) ||
        !std::isfinite(viewport.heightPixels) ||
        !(point.xPixels >= 0.0 && point.xPixels < viewport.widthPixels &&
          point.yPixels >= 0.0 && point.yPixels < viewport.heightPixels)) {
        return std::nullopt;
    }
    const double longitude =
        view.centerLongitudeDegrees +
        (point.xPixels - viewport.widthPixels / 2.0) / view.pixelsPerDegree;
    const double latitude =
        view.centerLatitudeDegrees -
        (point.yPixels - viewport.heightPixels / 2.0) / view.pixelsPerDegree;
    const auto coordinate = GeographicCoordinate::create(longitude, latitude);
    if (const auto *position = std::get_if<GeographicCoordinate>(&coordinate)) {
        return *position;
    }
    return std::nullopt;
}

std::optional<MapViewState> zoomMapView(const MapViewState &view,
                                        ViewportSize viewport,
                                        ViewportPoint anchor,
                                        double scaleFactor) {
    if (!std::isfinite(scaleFactor) || scaleFactor <= 0.0) {
        return std::nullopt;
    }
    const auto invariant = mapCoordinateAt(view, viewport, anchor);
    if (!invariant) {
        return std::nullopt;
    }

    const double newScale =
        std::clamp(view.pixelsPerDegree * scaleFactor, 0.125, 4096.0);
    const auto center = GeographicCoordinate::create(
        invariant->longitudeDegrees() -
            (anchor.xPixels - viewport.widthPixels / 2.0) / newScale,
        invariant->latitudeDegrees() +
            (anchor.yPixels - viewport.heightPixels / 2.0) / newScale);
    if (const auto *coordinate = std::get_if<GeographicCoordinate>(&center)) {
        return MapViewState{coordinate->longitudeDegrees(),
                            coordinate->latitudeDegrees(), newScale};
    }
    return std::nullopt;
}

} // namespace world_architect::geo
