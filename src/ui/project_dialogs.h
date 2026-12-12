#pragma once

#include <QString>

#include <optional>

class QWidget;

namespace world_architect::ui {

struct NewProjectRequest {
    QString parentDirectory;
    QString name;
};

enum class UnsavedProjectChoice { save, discard, cancel };

[[nodiscard]] std::optional<NewProjectRequest>
requestNewProject(QWidget &parent);
[[nodiscard]] std::optional<QString> requestOpenProject(QWidget &parent);
[[nodiscard]] std::optional<QString> requestProjectName(QWidget &parent,
                                                        const QString &name);
[[nodiscard]] UnsavedProjectChoice requestUnsavedProjectChoice(QWidget &parent);

} // namespace world_architect::ui
