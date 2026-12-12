#include "project_menu.h"

#include "error_dialog.h"
#include "main_window.h"
#include "project_dialogs.h"
#include "project_session.h"

#include <QAction>
#include <QMenu>
#include <QMenuBar>

namespace world_architect::app {
namespace {

QString createError(application::ProjectErrorCode error) {
    switch (error) {
    case application::ProjectErrorCode::invalidName:
        return QStringLiteral("请输入可用作目录名的项目名称。");
    case application::ProjectErrorCode::invalidDirectory:
        return QStringLiteral("请选择一个已有的上级目录。");
    case application::ProjectErrorCode::manifestError:
        return QStringLiteral(
            "无法创建项目。请检查目录权限，或使用其他项目名称。");
    }
    return {};
}

void displayProjectTitle(ui::MainWindow &window,
                         const application::OpenProject &project) {
    window.setWindowTitle(
        QStringLiteral("%1 — World Architect").arg(project.manifest.name));
}

} // namespace

void installProjectMenu(ui::MainWindow &window,
                        application::ProjectSession &session) {
    auto *bar = window.menuBar();
    auto *file = new QMenu(QStringLiteral("文件"), bar);
    bar->insertMenu(bar->actions().value(0), file);
    auto *create = file->addAction(QStringLiteral("新建项目…"));
    create->setObjectName(QStringLiteral("newProjectAction"));
    QObject::connect(create, &QAction::triggered, &window, [&window, &session] {
        const auto request = ui::requestNewProject(window);
        if (!request) {
            return;
        }
        if (const auto error =
                session.create(request->parentDirectory, request->name)) {
            ui::showErrorDialog(window, createError(error->code));
            return;
        }
        displayProjectTitle(window, *session.current());
    });

    auto *open = file->addAction(QStringLiteral("打开项目…"));
    open->setObjectName(QStringLiteral("openProjectAction"));
    QObject::connect(open, &QAction::triggered, &window, [&window, &session] {
        const auto directory = ui::requestOpenProject(window);
        if (!directory) {
            return;
        }
        if (session.open(*directory)) {
            ui::showErrorDialog(
                window,
                QStringLiteral(
                    "无法打开项目。请检查项目目录及 project.json 文件。"));
            return;
        }
        displayProjectTitle(window, *session.current());
    });
}

} // namespace world_architect::app
