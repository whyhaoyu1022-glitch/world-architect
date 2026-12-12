#include "map_canvas.h"

#include <QPainter>

#include <utility>

namespace world_architect::ui {

MapCanvas::MapCanvas(QWidget *parent, std::unique_ptr<MapRenderer> renderer,
                     geo::MapViewState view)
    : QWidget(parent), renderer_(std::move(renderer)), view_(view) {}

void MapCanvas::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    if (renderer_) {
        QPainter surface(this);
        renderer_->render(surface, size(), view_);
    }
}

} // namespace world_architect::ui
