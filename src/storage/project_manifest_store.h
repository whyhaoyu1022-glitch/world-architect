#pragma once

#include "project_manifest.h"

#include <variant>

namespace world_architect::storage {

enum class ManifestErrorCode {
    invalidContainer,
    readFailed,
    invalidJson,
    missingField,
    invalidFieldType,
    invalidFieldValue,
    unsupportedSchema,
    projectIdMismatch,
    busy,
    writeFailed,
    commitFailed
};

struct ManifestError {
    ManifestErrorCode code;
    QString field;
};

using ManifestReadResult = std::variant<domain::ProjectManifest, ManifestError>;

[[nodiscard]] ManifestReadResult
loadProjectManifest(const QString &projectDirectory);
[[nodiscard]] std::optional<ManifestError>
saveProjectManifest(const QString &projectDirectory,
                    const domain::ProjectManifest &manifest);

} // namespace world_architect::storage
