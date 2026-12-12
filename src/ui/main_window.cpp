#include "main_window.h"
#include "map_canvas.h"
#include "task_panel.h"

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
    auto *canvas = new MapCanvas(this);
    setCentralWidget(canvas);

    auto *coordinates = new QLabel(QStringLiteral("坐标 —"), statusBar());
    coordinates->setObjectName(QStringLiteral("mapCoordinateStatus"));
    statusBar()->addPermanentWidget(coordinates);
    connect(canvas, &MapCanvas::pointerCoordinateChanged, this,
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
    layers->setWidget(new QLabel(QStringLiteral("暂无图层"), layers));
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
