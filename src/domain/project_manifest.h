#pragma once

#include "planet_definition.h"

namespace world_architect::domain {

inline constexpr int projectSchemaVersion = 1;

struct ProjectManifest {
    QUuid id;
    QString name;
    QString applicationVersion;
    int schemaVersion = projectSchemaVersion;
    PlanetDefinition planet;

    bool operator==(const ProjectManifest &) const = default;
};

[[nodiscard]] std::optional<QString>
invalidManifestField(const ProjectManifest &manifest);

} // namespace world_architect::domain
