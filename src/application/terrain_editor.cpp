#include "terrain_editor.h"

#include <utility>

namespace world_architect::application {

TerrainEditor::TerrainEditor(raster::RasterSize size,
                             raster::BrushSamples source)
    : size_(size), source_(std::move(source)) {}

std::optional<double> TerrainEditor::elevation(raster::GridCell cell) const {
    if (!source_ || cell.column < 0 || cell.row < 0 ||
        cell.column >= size_.columns || cell.row >= size_.rows) {
        return std::nullopt;
    }
    return source_(cell);
}

TerrainEditor::Edits TerrainEditor::calculate(TerrainDab dab) const {
    const raster::BrushSamples read = [this](raster::GridCell cell) {
        return elevation(cell);
    };
    switch (dab.mode) {
    case BrushMode::Raise:
        return raster::raiseElevation(size_, dab.footprint, dab.meters, read);
    case BrushMode::Lower:
        return raster::lowerElevation(size_, dab.footprint, dab.meters, read);
    case BrushMode::Flatten:
        return raster::flattenElevation(size_, dab.footprint, dab.meters, read);
    case BrushMode::Smooth:
        return raster::smoothElevation(size_, dab.footprint, read);
    }
    return {};
}

void TerrainEditor::preview(TerrainDab dab) { preview_ = calculate(dab); }
void TerrainEditor::cancelPreview() { preview_.clear(); }
const TerrainEditor::Edits &TerrainEditor::previewEdits() const {
    return preview_;
}
} // namespace world_architect::application
