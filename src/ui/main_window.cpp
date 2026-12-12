#include "main_window.h"
#include "map_canvas.h"

#include <QDockWidget>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>

namespace world_architect::ui {

MainWindow::MainWindow() {
    setWindowTitle(QStringLiteral("World Architect"));
    setCentralWidget(new MapCanvas(this));

    auto *layers = new QDockWidget(QStringLiteral("图层"), this);
    layers->setObjectName(QStringLiteral("layersDock"));
    layers->setWidget(new QLabel(QStringLiteral("暂无图层"), layers));
    addDockWidget(Qt::LeftDockWidgetArea, layers);

    auto *viewMenu = menuBar()->addMenu(QStringLiteral("视图"));
    viewMenu->addAction(layers->toggleViewAction());
    resize(960, 640);
}

} // namespace world_architect::ui
