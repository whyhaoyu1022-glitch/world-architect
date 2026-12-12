#pragma once

#include <QString>

class QMainWindow;
class QWidget;

namespace world_architect::app {

[[nodiscard]] bool showDemImportPreview(QWidget &parent, const QString &path);
void installDemImportMenu(QMainWindow &window);

} // namespace world_architect::app
