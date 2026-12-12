#pragma once

#include <QHash>
#include <QTableWidget>
#include <QUuid>

namespace world_architect::ui {

enum class TaskState { running, succeeded, failed, canceled };

struct TaskUpdate {
    QUuid id;
    QString name;
    int percentage;
    TaskState state;
};

class TaskPanel final : public QTableWidget {
  public:
    explicit TaskPanel(QWidget *parent);
    void showUpdate(const TaskUpdate &update);

  private:
    QHash<QUuid, int> rows_;
};

} // namespace world_architect::ui
