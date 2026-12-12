#pragma once

#include "map_view_state.h"

#include <QWidget>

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

class MapCanvas final : public QWidget {
  public:
    explicit MapCanvas(QWidget *parent = nullptr,
                       std::unique_ptr<MapRenderer> renderer = {},
                       geo::MapViewState view = {});

    [[nodiscard]] geo::MapViewState viewState() const noexcept { return view_; }

  private:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

    std::unique_ptr<MapRenderer> renderer_;
    geo::MapViewState view_;
    std::optional<QPointF> dragPosition_;
};

} // namespace world_architect::ui
