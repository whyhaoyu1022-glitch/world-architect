#include "elevation_layers.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace world_architect::raster {

ElevationLayerStack::ElevationLayerStack(
    std::vector<ElevationQuerySource> sources)
    : sources_(std::move(sources)) {
    std::erase_if(sources_, [](const auto &source) {
        return !std::isfinite(source.resolutionMeters) ||
               source.resolutionMeters <= 0.0 || !source.sample;
    });
    std::stable_sort(sources_.begin(), sources_.end(),
                     [](const auto &a, const auto &b) {
                         return a.resolutionMeters < b.resolutionMeters;
                     });
}

ElevationSample ElevationLayerStack::sample(double x, double y) const {
    if (!std::isfinite(x) || !std::isfinite(y)) {
        return ElevationSampleError::outside;
    }
    auto fallback = ElevationSampleError::outside;
    for (const auto &source : sources_) {
        const auto result = source.sample(x, y);
        if (const auto *value = std::get_if<double>(&result)) {
            if (std::isfinite(*value)) {
                return *value;
            }
            fallback = ElevationSampleError::noData;
        } else {
            switch (std::get<ElevationSampleError>(result)) {
            case ElevationSampleError::outside:
                break;
            case ElevationSampleError::noData:
                fallback = ElevationSampleError::noData;
                break;
            case ElevationSampleError::readFailed:
                return ElevationSampleError::readFailed;
            }
        }
    }
    return fallback;
}

} // namespace world_architect::raster
