#include "map_canvas.h"
#include "map_view_transform.h"

#include <QMouseEvent>
#include <QPainter>

#include <cmath>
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

void MapCanvas::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    dragPosition_ = event->position();
    event->accept();
}

void MapCanvas::mouseMoveEvent(QMouseEvent *event) {
    if (!dragPosition_ || !event->buttons().testFlag(Qt::LeftButton)) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    const auto delta = event->position() - *dragPosition_;
    if (const auto panned = geo::panMapView(view_, delta.x(), delta.y())) {
        view_ = *panned;
        update();
    }
    dragPosition_ = event->position();
    event->accept();
}

void MapCanvas::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    dragPosition_.reset();
    event->accept();
}

void MapCanvas::wheelEvent(QWheelEvent *event) {
    if (event->angleDelta().y() == 0) {
        QWidget::wheelEvent(event);
        return;
    }
    const auto anchor = event->position();
    const geo::ViewportSize viewport{static_cast<double>(width()),
                                     static_cast<double>(height())};
    const double factor = std::pow(1.2, event->angleDelta().y() / 120.0);
    if (const auto zoomed = geo::zoomMapView(
            view_, viewport, {anchor.x(), anchor.y()}, factor)) {
        view_ = *zoomed;
        update();
    }
    event->accept();
}

} // namespace world_architect::ui
