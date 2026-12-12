#include "project_menu.h"

#include "error_dialog.h"
#include "main_window.h"
#include "project_dialogs.h"
#include "project_session.h"

#include <QAction>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>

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
    case application::ProjectErrorCode::noCurrentProject:
        return QStringLiteral("请先创建或打开项目。");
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
    auto *open = file->addAction(QStringLiteral("打开项目…"));
    open->setObjectName(QStringLiteral("openProjectAction"));
    auto *rename = file->addAction(QStringLiteral("重命名项目…"));
    rename->setObjectName(QStringLiteral("renameProjectAction"));
    auto *save = file->addAction(QStringLiteral("保存项目"));
    save->setObjectName(QStringLiteral("saveProjectAction"));
    save->setShortcut(QKeySequence::Save);

    const auto refresh = [&window, &session, rename, save] {
        const auto &current = session.current();
        rename->setEnabled(current.has_value());
        save->setEnabled(current.has_value());
        if (current) {
            displayProjectTitle(window, *current);
        }
    };
    refresh();

    const auto persist = [&window, &session] {
        if (session.save()) {
            ui::showErrorDialog(
                window,
                QStringLiteral(
                    "无法保存项目。请检查目录权限和项目文件占用情况。"));
            return false;
        }
        window.statusBar()->showMessage(QStringLiteral("项目已保存"), 3000);
        return true;
    };
    const auto mayLeaveProject = [&window, &session, persist] {
        if (!session.hasUnsavedChanges()) {
            return true;
        }
        switch (ui::requestUnsavedProjectChoice(window)) {
        case ui::UnsavedProjectChoice::save:
            return persist();
        case ui::UnsavedProjectChoice::discard:
            return true;
        case ui::UnsavedProjectChoice::cancel:
            return false;
        }
        return false;
    };
    window.setCloseGuard(mayLeaveProject);

    QObject::connect(
        create, &QAction::triggered, &window,
        [&window, &session, refresh, mayLeaveProject] {
            const auto request = ui::requestNewProject(window);
            if (!request || !mayLeaveProject()) {
                return;
            }
            if (const auto error =
                    session.create(request->parentDirectory, request->name)) {
                ui::showErrorDialog(window, createError(error->code));
                return;
            }
            refresh();
        });

    QObject::connect(
        open, &QAction::triggered, &window,
        [&window, &session, refresh, mayLeaveProject] {
            const auto directory = ui::requestOpenProject(window);
            if (!directory || !mayLeaveProject()) {
                return;
            }
            if (session.open(*directory)) {
                ui::showErrorDialog(
                    window,
                    QStringLiteral(
                        "无法打开项目。请检查项目目录及 project.json 文件。"));
                return;
            }
            refresh();
        });

    QObject::connect(
        rename, &QAction::triggered, &window, [&window, &session, refresh] {
            if (!session.current()) {
                return;
            }
            if (const auto name = ui::requestProjectName(
                    window, session.current()->manifest.name)) {
                if (session.rename(*name)) {
                    ui::showErrorDialog(window,
                                        QStringLiteral("请输入项目名称。"));
                    return;
                }
                refresh();
            }
        });

    QObject::connect(save, &QAction::triggered, &window, persist);
}

} // namespace world_architect::app
