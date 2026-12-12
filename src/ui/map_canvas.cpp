#include "map_canvas.h"
#include "map_view_transform.h"

#include <QMouseEvent>
#include <QPainter>

#include <cmath>
#include <utility>

namespace world_architect::ui {

MapCanvas::MapCanvas(QWidget *parent, std::unique_ptr<MapRenderer> renderer,
                     geo::MapViewState view)
    : QWidget(parent), renderer_(std::move(renderer)), view_(view) {
    setAutoFillBackground(true);
    setMouseTracking(true);
}

void MapCanvas::setElevationLayer(rendering::GrayscaleRange style,
                                  ElevationPainter paint) {
    elevation_.emplace(style);
    paintElevation_ = std::move(paint);
    update();
}

void MapCanvas::setElevationVisible(bool visible) {
    if (elevation_ && elevation_->isVisible() != visible) {
        elevation_->setVisible(visible);
        update();
    }
}

void MapCanvas::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    if (renderer_) {
        QPainter surface(this);
        renderer_->render(surface, size(), view_);
    }
    if (elevation_ && elevation_->isVisible() && paintElevation_) {
        QPainter surface(this);
        paintElevation_(*elevation_, surface, size(), view_);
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
        reportPointerAt(event->position());
        QWidget::mouseMoveEvent(event);
        return;
    }
    const auto delta = event->position() - *dragPosition_;
    if (const auto panned = geo::panMapView(view_, delta.x(), delta.y())) {
        view_ = *panned;
        update();
    }
    dragPosition_ = event->position();
    reportPointerAt(event->position());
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

void MapCanvas::leaveEvent(QEvent *event) {
    emit pointerCoordinateChanged(std::nullopt);
    QWidget::leaveEvent(event);
}

void MapCanvas::reportPointerAt(QPointF position) {
    const geo::ViewportSize viewport{static_cast<double>(width()),
                                     static_cast<double>(height())};
    emit pointerCoordinateChanged(
        geo::mapCoordinateAt(view_, viewport, {position.x(), position.y()}));
}

} // namespace world_architect::ui
