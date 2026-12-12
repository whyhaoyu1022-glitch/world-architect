#pragma once

#include <QMainWindow>
#include <QUuid>

class QLabel;

namespace world_architect::ui {

class TaskPanel;
struct TaskUpdate;

class MainWindow final : public QMainWindow {
  public:
    MainWindow();
    void setSelectedObjectId(const QUuid &id);
    void showTaskUpdate(const TaskUpdate &update);

  private:
    QLabel *selectionLabel_;
    TaskPanel *taskPanel_;
};

} // namespace world_architect::ui
