#pragma once

#include "elevation_sampling.h"

#include <vector>

namespace world_architect::raster {

struct ElevationQuerySource {
    double resolutionMeters;
    std::function<ElevationSample(double x, double y)> sample;
};

class ElevationLayerStack {
  public:
    explicit ElevationLayerStack(std::vector<ElevationQuerySource> sources);

    [[nodiscard]] ElevationSample sample(double x, double y) const;

  private:
    std::vector<ElevationQuerySource> sources_;
};

} // namespace world_architect::raster
