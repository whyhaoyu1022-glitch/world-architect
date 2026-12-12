#pragma once

#include "elevation_sampling.h"

#include <optional>
#include <string>
#include <vector>

namespace world_architect::raster {

enum class ElevationInterpolation { nearest, bilinear };

struct ElevationSourceDetails {
    std::string layerId;
    std::string elevationUnit;
    ElevationInterpolation interpolation;
    std::string verticalDatumId;
};

struct ElevationQueryResult {
    // A numeric sample is covered. Other states preserve the precise reason.
    ElevationSample sample;
    std::optional<ElevationSourceDetails> source;
    std::optional<double> resolutionMeters;
};

struct ElevationQuerySource {
    double resolutionMeters;
    std::function<ElevationSample(double x, double y)> sample;
    std::optional<ElevationSourceDetails> details = std::nullopt;
};

class ElevationLayerStack {
  public:
    explicit ElevationLayerStack(std::vector<ElevationQuerySource> sources);

    [[nodiscard]] ElevationQueryResult query(double x, double y) const;
    [[nodiscard]] ElevationSample sample(double x, double y) const;

  private:
    std::vector<ElevationQuerySource> sources_;
};

} // namespace world_architect::raster
