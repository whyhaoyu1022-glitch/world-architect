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
    return query(x, y).sample;
}

ElevationQueryResult ElevationLayerStack::query(double x, double y) const {
    ElevationQueryResult fallback{ElevationSampleError::outside, std::nullopt,
                                  std::nullopt};
    if (!std::isfinite(x) || !std::isfinite(y)) {
        return fallback;
    }
    for (const auto &source : sources_) {
        auto result = source.sample(x, y);
        if (const auto *value = std::get_if<double>(&result)) {
            if (std::isfinite(*value)) {
                return {result, source.details, source.resolutionMeters};
            }
            result = ElevationSampleError::noData;
        }

        switch (std::get<ElevationSampleError>(result)) {
        case ElevationSampleError::outside:
            break;
        case ElevationSampleError::noData:
            if (!fallback.resolutionMeters) {
                fallback = {result, source.details, source.resolutionMeters};
            }
            break;
        case ElevationSampleError::readFailed:
            return {result, source.details, source.resolutionMeters};
        }
    }
    return fallback;
}

} // namespace world_architect::raster
