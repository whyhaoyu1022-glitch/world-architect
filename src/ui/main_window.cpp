#include "main_window.h"
#include "map_canvas.h"
#include "task_panel.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QDockWidget>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>

#include <utility>

namespace world_architect::ui {

MainWindow::MainWindow() {
    setWindowTitle(QStringLiteral("World Architect"));
    canvas_ = new MapCanvas(this);
    setCentralWidget(canvas_);

    auto *coordinates = new QLabel(QStringLiteral("坐标 —"), statusBar());
    coordinates->setObjectName(QStringLiteral("mapCoordinateStatus"));
    statusBar()->addPermanentWidget(coordinates);
    connect(canvas_, &MapCanvas::pointerCoordinateChanged, this,
            [coordinates](
                const std::optional<geo::GeographicCoordinate> &coordinate) {
                coordinates->setText(
                    coordinate
                        ? QStringLiteral("经度 %1°  纬度 %2°")
                              .arg(coordinate->longitudeDegrees(), 0, 'f', 6)
                              .arg(coordinate->latitudeDegrees(), 0, 'f', 6)
                        : QStringLiteral("坐标 —"));
            });

    auto *layers = new QDockWidget(QStringLiteral("图层"), this);
    layers->setObjectName(QStringLiteral("layersDock"));
    layerVisibility_ = new QCheckBox(QStringLiteral("暂无图层"), layers);
    layerVisibility_->setObjectName(QStringLiteral("elevationLayerVisible"));
    layerVisibility_->setEnabled(false);
    connect(layerVisibility_, &QCheckBox::toggled, canvas_,
            &MapCanvas::setElevationVisible);
    layers->setWidget(layerVisibility_);
    addDockWidget(Qt::LeftDockWidgetArea, layers);

    auto *attributes = new QDockWidget(QStringLiteral("属性"), this);
    attributes->setObjectName(QStringLiteral("attributesDock"));
    selectionLabel_ = new QLabel(attributes);
    selectionLabel_->setObjectName(QStringLiteral("selectedObjectIdentity"));
    selectionLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    attributes->setWidget(selectionLabel_);
    addDockWidget(Qt::RightDockWidgetArea, attributes);
    setSelectedObjectId({});

    auto *tasks = new QDockWidget(QStringLiteral("后台任务"), this);
    tasks->setObjectName(QStringLiteral("tasksDock"));
    taskPanel_ = new TaskPanel(tasks);
    tasks->setWidget(taskPanel_);
    addDockWidget(Qt::BottomDockWidgetArea, tasks);

    auto *viewMenu = menuBar()->addMenu(QStringLiteral("视图"));
    viewMenu->addAction(layers->toggleViewAction());
    viewMenu->addAction(attributes->toggleViewAction());
    viewMenu->addAction(tasks->toggleViewAction());
    resize(960, 640);
}

void MainWindow::setElevationLayer(const QString &name,
                                   rendering::GrayscaleRange style,
                                   ElevationPainter paint) {
    canvas_->setElevationLayer(style, std::move(paint));
    layerVisibility_->setText(name);
    layerVisibility_->setEnabled(true);
    layerVisibility_->setChecked(true);
}

void MainWindow::setSelectedObjectId(const QUuid &id) {
    selectionLabel_->setText(id.isNull() ? QStringLiteral("未选择对象")
                                         : id.toString(QUuid::WithoutBraces));
}

void MainWindow::showTaskUpdate(const TaskUpdate &update) {
    taskPanel_->showUpdate(update);
}

void MainWindow::setCloseGuard(std::function<bool()> guard) {
    closeGuard_ = std::move(guard);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (closeGuard_ && !closeGuard_()) {
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}

} // namespace world_architect::ui
