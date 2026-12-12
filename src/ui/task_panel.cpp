#include "task_panel.h"

#include <QHeaderView>

#include <algorithm>

namespace world_architect::ui {
namespace {

QString stateText(TaskState state) {
    switch (state) {
    case TaskState::running:
        return QStringLiteral("进行中");
    case TaskState::succeeded:
        return QStringLiteral("已完成");
    case TaskState::failed:
        return QStringLiteral("失败");
    case TaskState::canceled:
        return QStringLiteral("已取消");
    }
    return {};
}

} // namespace

TaskPanel::TaskPanel(QWidget *parent) : QTableWidget(0, 3, parent) {
    setObjectName(QStringLiteral("taskTable"));
    setHorizontalHeaderLabels({QStringLiteral("任务"), QStringLiteral("进度"),
                               QStringLiteral("状态")});
    horizontalHeader()->setStretchLastSection(true);
    verticalHeader()->hide();
    setEditTriggers(QAbstractItemView::NoEditTriggers);
}

void TaskPanel::showUpdate(const TaskUpdate &update) {
    if (update.id.isNull()) {
        return;
    }

    int row = rows_.value(update.id, -1);
    if (row == -1) {
        row = rowCount();
        rows_.insert(update.id, row);
        insertRow(row);
        for (int column = 0; column < columnCount(); ++column) {
            setItem(row, column, new QTableWidgetItem);
        }
        item(row, 0)->setData(Qt::UserRole, update.id);
    } else if (item(row, 2)->data(Qt::UserRole).toInt() !=
               static_cast<int>(TaskState::running)) {
        return;
    }

    const auto percentage = update.state == TaskState::succeeded
                                ? 100
                                : std::clamp(update.percentage, 0, 100);
    item(row, 0)->setText(update.name);
    item(row, 1)->setText(QStringLiteral("%1%").arg(percentage));
    item(row, 2)->setText(stateText(update.state));
    item(row, 2)->setData(Qt::UserRole, static_cast<int>(update.state));
}

} // namespace world_architect::ui
