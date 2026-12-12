#pragma once

namespace world_architect::application {
class ProjectSession;
}

namespace world_architect::ui {
class MainWindow;
}

namespace world_architect::app {

void installProjectMenu(ui::MainWindow &window,
                        application::ProjectSession &session);

} // namespace world_architect::app
