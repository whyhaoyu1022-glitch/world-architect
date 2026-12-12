#pragma once

#include <QString>

#include <optional>

class QWidget;

namespace world_architect::ui {

struct NewProjectRequest {
    QString parentDirectory;
    QString name;
};

[[nodiscard]] std::optional<NewProjectRequest>
requestNewProject(QWidget &parent);
[[nodiscard]] std::optional<QString> requestOpenProject(QWidget &parent);

} // namespace world_architect::ui
