#pragma once

#include "map_view_state.h"

#include <QWidget>

#include <memory>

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

  private:
    void paintEvent(QPaintEvent *event) override;

    std::unique_ptr<MapRenderer> renderer_;
    geo::MapViewState view_;
};

} // namespace world_architect::ui
