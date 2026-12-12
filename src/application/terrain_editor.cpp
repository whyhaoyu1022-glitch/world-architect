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
    const auto found = changed_.find({cell.column, cell.row});
    if (found != changed_.end()) {
        return found->second;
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
void TerrainEditor::setElevation(Key key, double value) {
    if (source_({key.first, key.second}) == value) {
        changed_.erase(key);
    } else {
        changed_[key] = value;
    }
}

bool TerrainEditor::beginStroke() {
    if (active_) {
        return false;
    }
    cancelPreview();
    active_.emplace();
    return true;
}

bool TerrainEditor::appendDab(TerrainDab dab) {
    if (!active_) {
        return false;
    }
    cancelPreview();
    const auto edits = calculate(dab);
    for (const auto &edit : edits) {
        const Key key{edit.cell.column, edit.cell.row};
        auto it = active_->try_emplace(key, edit).first;
        it->second.after = edit.after;
        if (it->second.before == edit.after) {
            active_->erase(it);
        }
        setElevation(key, edit.after);
    }
    return !edits.empty();
}

bool TerrainEditor::endStroke() {
    if (!active_) {
        return false;
    }
    cancelPreview();
    const bool modified = !active_->empty();
    if (modified) {
        history_.push_back(std::move(*active_));
        undone_.clear();
    }
    active_.reset();
    return modified;
}

void TerrainEditor::restore(const Stroke &stroke) {
    cancelPreview();
    for (const auto &[key, edit] : stroke) {
        setElevation(key, edit.before);
    }
}

void TerrainEditor::cancelStroke() {
    if (active_) {
        restore(*active_);
        active_.reset();
    }
}

bool TerrainEditor::undo() {
    if (active_ || history_.empty()) {
        return false;
    }
    restore(history_.back());
    undone_.push_back(std::move(history_.back()));
    history_.pop_back();
    return true;
}

bool TerrainEditor::redo() {
    if (active_ || undone_.empty()) {
        return false;
    }
    cancelPreview();
    for (const auto &[key, edit] : undone_.back()) {
        setElevation(key, edit.after);
    }
    history_.push_back(std::move(undone_.back()));
    undone_.pop_back();
    return true;
}
} // namespace world_architect::application
