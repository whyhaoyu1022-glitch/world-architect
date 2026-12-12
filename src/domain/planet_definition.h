#pragma once

#include <QString>
#include <QUuid>

#include <optional>

namespace world_architect::domain {

enum class PlanetShape { sphere, oblateSpheroid };

struct PlanetDefinition {
    QUuid id;
    QString name;
    PlanetShape shape = PlanetShape::sphere;
    double semiMajorAxisMeters = 0.0;
    double inverseFlattening = 0.0;
    QString angularUnit = QStringLiteral("degree");
    QString linearUnit = QStringLiteral("meter");
    QString verticalDatumId;
    double seaLevelHeightMeters = 0.0;
    QString crsDefinition;
    std::optional<QString> createdByTemplate;

    bool operator==(const PlanetDefinition &) const = default;
};

[[nodiscard]] PlanetDefinition earthLikePlanet(const QUuid &planetId);
[[nodiscard]] std::optional<QString>
invalidPlanetField(const PlanetDefinition &planet);

} // namespace world_architect::domain
