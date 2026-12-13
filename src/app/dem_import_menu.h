#pragma once

#include <QString>

class QMainWindow;
class QWidget;

namespace world_architect::application {
class ProjectSession;
}

namespace world_architect::app {

[[nodiscard]] bool
previewDemImportForProject(QWidget &parent,
                           application::ProjectSession &projects,
                           const QString &path);
void installDemImportMenu(QMainWindow &window,
                          application::ProjectSession &projects);

} // namespace world_architect::app
