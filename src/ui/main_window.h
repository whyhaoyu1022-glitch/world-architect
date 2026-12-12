#pragma once

#include <QMainWindow>
#include <QUuid>

#include <functional>

class QCloseEvent;
class QLabel;

namespace world_architect::ui {

class TaskPanel;
struct TaskUpdate;

class MainWindow final : public QMainWindow {
  public:
    MainWindow();
    void setSelectedObjectId(const QUuid &id);
    void showTaskUpdate(const TaskUpdate &update);
    void setCloseGuard(std::function<bool()> guard);

  protected:
    void closeEvent(QCloseEvent *event) override;

  private:
    QLabel *selectionLabel_;
    TaskPanel *taskPanel_;
    std::function<bool()> closeGuard_;
};

} // namespace world_architect::ui
