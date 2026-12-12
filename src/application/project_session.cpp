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
    return std::nullopt;
}

} // namespace world_architect::application
