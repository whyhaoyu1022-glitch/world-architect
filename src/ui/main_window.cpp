#include "main_window.h"

namespace world_architect::ui {

MainWindow::MainWindow() {
    setWindowTitle(QStringLiteral("World Architect"));
    resize(960, 640);
}

} // namespace world_architect::ui
