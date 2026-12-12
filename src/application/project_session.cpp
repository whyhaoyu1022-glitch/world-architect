#include "project_session.h"

#include <QDir>
#include <QFileInfo>

#include <algorithm>
#include <utility>

namespace world_architect::application {
namespace {

bool validDirectoryName(const QString &name) {
    if (name.isEmpty() || name.endsWith(QLatin1Char('.'))) {
        return false;
    }
    const QString invalid = QStringLiteral("\\/:*?\"<>|");
    return std::none_of(name.begin(), name.end(), [&invalid](QChar ch) {
        return ch.unicode() < 32 || invalid.contains(ch);
    });
}

} // namespace

std::optional<ProjectError>
ProjectSession::create(const QString &parentDirectory, const QString &name) {
    const auto projectName = name.trimmed();
    if (!validDirectoryName(projectName)) {
        return ProjectError{ProjectErrorCode::invalidName};
    }
    if (!QDir::isAbsolutePath(parentDirectory) ||
        !QFileInfo(parentDirectory).isDir()) {
        return ProjectError{ProjectErrorCode::invalidDirectory};
    }

    auto directory =
        QDir(parentDirectory)
            .absoluteFilePath(projectName + QStringLiteral(".wproj"));
    domain::ProjectManifest manifest{
        .id = QUuid::createUuid(),
        .name = projectName,
        .applicationVersion = QStringLiteral("0.1.0-alpha"),
        .planet = domain::earthLikePlanet(QUuid::createUuid()),
    };
    if (const auto error = storage::saveProjectManifest(directory, manifest)) {
        return ProjectError{ProjectErrorCode::manifestError, *error};
    }

    current_ = OpenProject{std::move(directory), std::move(manifest)};
    pendingDemImport_.reset();
    savedName_ = current_->manifest.name;
    return std::nullopt;
}

std::optional<ProjectError> ProjectSession::open(const QString &directory) {
    if (!QDir::isAbsolutePath(directory) || !QFileInfo(directory).isDir()) {
        return ProjectError{ProjectErrorCode::invalidDirectory};
    }
    auto opened = storage::loadProjectManifest(directory);
    if (const auto *error = std::get_if<storage::ManifestError>(&opened)) {
        return ProjectError{ProjectErrorCode::manifestError, *error};
    }
    current_ =
        OpenProject{QDir(directory).absolutePath(),
                    std::get<domain::ProjectManifest>(std::move(opened))};
    pendingDemImport_.reset();
    savedName_ = current_->manifest.name;
    return std::nullopt;
}

std::optional<ProjectError> ProjectSession::rename(const QString &name) {
    if (!current_) {
        return ProjectError{ProjectErrorCode::noCurrentProject};
    }
    const auto updated = name.trimmed();
    if (updated.isEmpty()) {
        return ProjectError{ProjectErrorCode::invalidName};
    }
    current_->manifest.name = updated;
    return std::nullopt;
}

std::optional<ProjectError> ProjectSession::save() {
    if (!current_) {
        return ProjectError{ProjectErrorCode::noCurrentProject};
    }
    if (const auto error = storage::saveProjectManifest(current_->directory,
                                                        current_->manifest)) {
        return ProjectError{ProjectErrorCode::manifestError, *error};
    }
    savedName_ = current_->manifest.name;
    return std::nullopt;
}

bool ProjectSession::stageDemImport(DemImportRequest request) {
    if (!current_) {
        return false;
    }
    pendingDemImport_ = std::move(request);
    return true;
}

bool ProjectSession::hasUnsavedChanges() const {
    return current_ && current_->manifest.name != savedName_;
}

} // namespace world_architect::application
