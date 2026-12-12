#pragma once

#include "project_manifest_store.h"

namespace world_architect::application {

enum class ProjectErrorCode {
    invalidName,
    invalidDirectory,
    manifestError,
    noCurrentProject
};

struct ProjectError {
    ProjectErrorCode code;
    std::optional<storage::ManifestError> manifestError = {};
};

struct OpenProject {
    QString directory;
    domain::ProjectManifest manifest;
};

class ProjectSession {
  public:
    [[nodiscard]] std::optional<ProjectError>
    create(const QString &parentDirectory, const QString &name);
    [[nodiscard]] std::optional<ProjectError> open(const QString &directory);
    [[nodiscard]] std::optional<ProjectError> rename(const QString &name);
    [[nodiscard]] std::optional<ProjectError> save();
    [[nodiscard]] bool hasUnsavedChanges() const;
    [[nodiscard]] const std::optional<OpenProject> &current() const noexcept {
        return current_;
    }

  private:
    std::optional<OpenProject> current_;
    QString savedName_;
};

} // namespace world_architect::application
