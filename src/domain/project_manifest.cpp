#include "project_manifest.h"

namespace world_architect::domain {

std::optional<QString> invalidManifestField(const ProjectManifest &manifest) {
    if (manifest.schemaVersion != projectSchemaVersion) {
        return QStringLiteral("schema_version");
    }
    if (manifest.id.isNull()) {
        return QStringLiteral("project_id");
    }
    if (manifest.name.trimmed().isEmpty()) {
        return QStringLiteral("name");
    }
    if (manifest.applicationVersion.trimmed().isEmpty()) {
        return QStringLiteral("app_version");
    }
    if (const auto invalidField = invalidPlanetField(manifest.planet)) {
        return QStringLiteral("planet.") + *invalidField;
    }
    return std::nullopt;
}

} // namespace world_architect::domain
