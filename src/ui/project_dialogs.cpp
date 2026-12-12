#include "project_dialogs.h"

#include <QAbstractButton>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>

namespace world_architect::ui {
namespace {

void addDirectoryRow(QFormLayout &form, QLineEdit &directory,
                     const QString &label, const QString &title) {
    auto *parent = directory.parentWidget();
    auto *browse = new QPushButton(QStringLiteral("浏览…"), parent);
    auto *row = new QHBoxLayout;
    row->addWidget(&directory);
    row->addWidget(browse);
    form.addRow(label, row);
    QObject::connect(
        browse, &QPushButton::clicked, &directory, [&directory, title, parent] {
            const auto selected = QFileDialog::getExistingDirectory(
                parent, title, directory.text());
            if (!selected.isEmpty()) {
                directory.setText(selected);
            }
        });
}

bool acceptProjectDialog(QDialog &dialog, QFormLayout &form,
                         const QString &action) {
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                             &dialog);
    buttons.button(QDialogButtonBox::Ok)->setText(action);
    buttons.button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    form.addRow(&buttons);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog,
                     &QDialog::accept);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog,
                     &QDialog::reject);
    return dialog.exec() == QDialog::Accepted;
}

} // namespace

std::optional<NewProjectRequest> requestNewProject(QWidget &parent) {
    QDialog dialog(&parent);
    dialog.setObjectName(QStringLiteral("newProjectDialog"));
    dialog.setWindowTitle(QStringLiteral("新建项目"));
    QFormLayout form(&dialog);

    QLineEdit name(&dialog);
    name.setObjectName(QStringLiteral("newProjectName"));
    form.addRow(QStringLiteral("项目名称"), &name);

    QLineEdit directory(
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
        &dialog);
    directory.setObjectName(QStringLiteral("newProjectParentDirectory"));
    addDirectoryRow(form, directory, QStringLiteral("保存到"),
                    QStringLiteral("选择项目的上级目录"));
    name.setFocus();

    if (!acceptProjectDialog(dialog, form, QStringLiteral("创建"))) {
        return std::nullopt;
    }
    return NewProjectRequest{directory.text(), name.text()};
}

std::optional<QString> requestOpenProject(QWidget &parent) {
    QDialog dialog(&parent);
    dialog.setWindowTitle(QStringLiteral("打开项目"));
    dialog.setObjectName(QStringLiteral("openProjectDialog"));
    QFormLayout form(&dialog);
    QLineEdit directory(&dialog);
    directory.setObjectName(QStringLiteral("openProjectDirectory"));
    addDirectoryRow(form, directory, QStringLiteral("项目目录"),
                    QStringLiteral("选择项目目录"));
    if (!acceptProjectDialog(dialog, form, QStringLiteral("打开"))) {
        return std::nullopt;
    }
    return directory.text();
}

std::optional<QString> requestProjectName(QWidget &parent,
                                          const QString &name) {
    QInputDialog dialog(&parent);
    dialog.setObjectName(QStringLiteral("renameProjectDialog"));
    dialog.setWindowTitle(QStringLiteral("重命名项目"));
    dialog.setLabelText(QStringLiteral("项目名称"));
    dialog.setTextValue(name);
    dialog.setOkButtonText(QStringLiteral("确定"));
    dialog.setCancelButtonText(QStringLiteral("取消"));
    if (dialog.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    return dialog.textValue();
}

UnsavedProjectChoice requestUnsavedProjectChoice(QWidget &parent) {
    QMessageBox dialog(QMessageBox::Question, QStringLiteral("未保存的修改"),
                       QStringLiteral("是否保存当前项目的修改？"),
                       QMessageBox::Save | QMessageBox::Discard |
                           QMessageBox::Cancel,
                       &parent);
    dialog.setObjectName(QStringLiteral("unsavedProjectDialog"));
    dialog.button(QMessageBox::Save)->setText(QStringLiteral("保存"));
    dialog.button(QMessageBox::Discard)->setText(QStringLiteral("放弃"));
    dialog.button(QMessageBox::Cancel)->setText(QStringLiteral("取消"));
    dialog.setDefaultButton(QMessageBox::Cancel);
    dialog.setEscapeButton(QMessageBox::Cancel);
    switch (dialog.exec()) {
    case QMessageBox::Save:
        return UnsavedProjectChoice::save;
    case QMessageBox::Discard:
        return UnsavedProjectChoice::discard;
    default:
        return UnsavedProjectChoice::cancel;
    }
}

} // namespace world_architect::ui
