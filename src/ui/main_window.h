#pragma once

#include "map_canvas.h"

#include <QMainWindow>
#include <QUuid>

#include <functional>

class QCheckBox;
class QCloseEvent;
class QLabel;

namespace world_architect::ui {

class TaskPanel;
struct TaskUpdate;

class MainWindow final : public QMainWindow {
  public:
    MainWindow();
    void setElevationLayer(const QString &name, rendering::GrayscaleRange style,
                           ElevationPainter paint);
    void setSelectedObjectId(const QUuid &id);
    void showTaskUpdate(const TaskUpdate &update);
    void setCloseGuard(std::function<bool()> guard);

  protected:
    void closeEvent(QCloseEvent *event) override;

  private:
    MapCanvas *canvas_;
    QCheckBox *layerVisibility_;
    QLabel *selectionLabel_;
    TaskPanel *taskPanel_;
    std::function<bool()> closeGuard_;
};

} // namespace world_architect::ui
