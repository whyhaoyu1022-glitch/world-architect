#pragma once
#include "elevation_brush.h"
#include <map>
#include <utility>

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

    bool beginStroke();
    bool appendDab(TerrainDab dab);
    bool endStroke();
    void cancelStroke();
    bool undo();
    bool redo();

  private:
    using Key = std::pair<int, int>;
    using Stroke = std::map<Key, raster::ElevationEdit>;
    void setElevation(Key key, double value);
    void restore(const Stroke &stroke);
    std::map<Key, double> changed_;
    std::optional<Stroke> active_;
    std::vector<Stroke> history_;
    std::vector<Stroke> undone_;

    using Edits = std::vector<raster::ElevationEdit>;
    [[nodiscard]] Edits calculate(TerrainDab dab) const;
    raster::RasterSize size_;
    raster::BrushSamples source_;
    Edits preview_;
};
} // namespace world_architect::application
