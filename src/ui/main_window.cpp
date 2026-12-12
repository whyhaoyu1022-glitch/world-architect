#include "main_window.h"
#include "map_canvas.h"

namespace world_architect::ui {

MainWindow::MainWindow() {
    setWindowTitle(QStringLiteral("World Architect"));
    setCentralWidget(new MapCanvas(this));
    resize(960, 640);
}

} // namespace world_architect::ui
