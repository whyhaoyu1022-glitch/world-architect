#include "project_dialogs.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>

namespace world_architect::ui {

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
    QPushButton browse(QStringLiteral("浏览…"), &dialog);
    auto *destination = new QHBoxLayout;
    destination->addWidget(&directory);
    destination->addWidget(&browse);
    form.addRow(QStringLiteral("保存到"), destination);
    QObject::connect(&browse, &QPushButton::clicked, &dialog, [&] {
        const auto chosen = QFileDialog::getExistingDirectory(
            &dialog, QStringLiteral("选择项目的上级目录"), directory.text());
        if (!chosen.isEmpty()) {
            directory.setText(chosen);
        }
    });

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                             &dialog);
    buttons.button(QDialogButtonBox::Ok)->setText(QStringLiteral("创建"));
    buttons.button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    form.addRow(&buttons);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog,
                     &QDialog::accept);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog,
                     &QDialog::reject);
    name.setFocus();

    if (dialog.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    return NewProjectRequest{directory.text(), name.text()};
}

std::optional<QString> requestOpenProject(QWidget &parent) {
    QFileDialog dialog(&parent, QStringLiteral("打开项目"));
    dialog.setObjectName(QStringLiteral("openProjectDialog"));
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setLabelText(QFileDialog::Accept, QStringLiteral("打开"));
    dialog.setLabelText(QFileDialog::Reject, QStringLiteral("取消"));
    if (dialog.exec() != QDialog::Accepted ||
        dialog.selectedFiles().isEmpty()) {
        return std::nullopt;
    }
    return dialog.selectedFiles().first();
}

} // namespace world_architect::ui
