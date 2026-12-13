#include "elevation_layer_view.h"

#include <QPainter>

namespace world_architect::rendering {

ElevationLayerView::ElevationLayerView(GrayscaleRange style) : style_(style) {}

void ElevationLayerView::setVisible(bool visible) noexcept {
    visible_ = visible;
}

bool ElevationLayerView::isVisible() const noexcept { return visible_; }

void ElevationLayerView::paintTile(QPainter &canvas, const QRect &destination,
                                   QSize tileSize,
                                   std::span<const double> samples,
                                   std::optional<double> noData) const {
    if (visible_) {
        canvas.drawImage(destination, renderElevationGrayscale(
                                          tileSize, samples, style_, noData));
    }
}

} // namespace world_architect::rendering
