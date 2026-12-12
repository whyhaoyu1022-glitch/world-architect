#pragma once
#include "elevation_brush.h"

namespace world_architect::application {

enum class BrushMode { Raise, Lower, Flatten, Smooth };

struct TerrainDab {
    raster::BrushFootprint footprint;
    BrushMode mode;
    double meters;
};

class TerrainEditor {
  public:
    TerrainEditor(raster::RasterSize size, raster::BrushSamples source);
    [[nodiscard]] std::optional<double> elevation(raster::GridCell cell) const;

    void preview(TerrainDab dab);
    void cancelPreview();
    [[nodiscard]] const std::vector<raster::ElevationEdit> &
    previewEdits() const;

  private:
    using Edits = std::vector<raster::ElevationEdit>;
    [[nodiscard]] Edits calculate(TerrainDab dab) const;
    raster::RasterSize size_;
    raster::BrushSamples source_;
    Edits preview_;
};
} // namespace world_architect::application
