#pragma once

namespace world_architect::geo {

struct MapViewState {
    double centerLongitudeDegrees = 0.0;
    double centerLatitudeDegrees = 0.0;
    double pixelsPerDegree = 1.0;

    bool operator==(const MapViewState &) const = default;
};

} // namespace world_architect::geo
