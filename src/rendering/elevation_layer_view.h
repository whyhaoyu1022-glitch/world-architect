#pragma once

#include "elevation_grayscale.h"

#include <QRect>

class QPainter;

namespace world_architect::rendering {

class ElevationLayerView {
  public:
    explicit ElevationLayerView(GrayscaleRange style);

    void setVisible(bool visible) noexcept;
    [[nodiscard]] bool isVisible() const noexcept;
    void paintTile(QPainter &canvas, const QRect &destination, QSize tileSize,
                   std::span<const double> samples,
                   std::optional<double> noData = std::nullopt) const;

  private:
    GrayscaleRange style_;
    bool visible_ = true;
};

} // namespace world_architect::rendering
