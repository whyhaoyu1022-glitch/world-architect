#pragma once

#include <QMainWindow>
#include <QUuid>

class QLabel;

namespace world_architect::ui {

class MainWindow final : public QMainWindow {
  public:
    MainWindow();
    void setSelectedObjectId(const QUuid &id);

  private:
    QLabel *selectionLabel_;
};

} // namespace world_architect::ui
