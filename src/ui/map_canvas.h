#pragma once

#include "elevation_layer_view.h"
#include "geographic_coordinate.h"
#include "map_view_state.h"

#include <QWidget>

#include <functional>
#include <memory>
#include <optional>

class QPainter;

namespace world_architect::ui {

class MapRenderer {
  public:
    virtual ~MapRenderer() = default;
    virtual void render(QPainter &surface, QSize viewport,
                        const geo::MapViewState &view) = 0;
};

// The provider supplies visible tiles for the current viewport. The canvas
// retains only the drawing style and the provider, not the source DEM.
using ElevationPainter =
    std::function<void(const rendering::ElevationLayerView &, QPainter &, QSize,
                       const geo::MapViewState &)>;

class MapCanvas final : public QWidget {
    Q_OBJECT

  public:
    explicit MapCanvas(QWidget *parent = nullptr,
                       std::unique_ptr<MapRenderer> renderer = {},
                       geo::MapViewState view = {});

    [[nodiscard]] geo::MapViewState viewState() const noexcept { return view_; }

    void setElevationLayer(rendering::GrayscaleRange style,
                           ElevationPainter paint);
    void setElevationVisible(bool visible);

  signals:
    void pointerCoordinateChanged(
        const std::optional<geo::GeographicCoordinate> &coordinate);

  private:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void reportPointerAt(QPointF position);

    std::unique_ptr<MapRenderer> renderer_;
    geo::MapViewState view_;
    std::optional<rendering::ElevationLayerView> elevation_;
    ElevationPainter paintElevation_;
    std::optional<QPointF> dragPosition_;
};

} // namespace world_architect::ui
