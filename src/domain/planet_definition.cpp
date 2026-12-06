#include "planet_definition.h"

#include <cmath>

namespace world_architect::domain {

PlanetDefinition earthLikePlanet(const QUuid &planetId) {
    return {
        .id = planetId,
        .name = QStringLiteral("类地星球"),
        .shape = PlanetShape::oblateSpheroid,
        .semiMajorAxisMeters = 6378137.0,
        .inverseFlattening = 298.257223563,
        .verticalDatumId = QStringLiteral("wgs84_ellipsoid"),
        .crsDefinition = QString::fromUtf8(R"wkt(GEOGCRS["WGS 84",
    DATUM["World Geodetic System 1984",ELLIPSOID["WGS 84",6378137,298.257223563,LENGTHUNIT["metre",1]]],
    PRIMEM["Greenwich",0,ANGLEUNIT["degree",0.0174532925199433]],
    CS[ellipsoidal,2],
    AXIS["geodetic latitude (Lat)",north,ORDER[1],ANGLEUNIT["degree",0.0174532925199433]],
    AXIS["geodetic longitude (Lon)",east,ORDER[2],ANGLEUNIT["degree",0.0174532925199433]]])wkt"),
        .createdByTemplate = QStringLiteral("earth_like"),
    };
}

std::optional<QString> invalidPlanetField(const PlanetDefinition &planet) {
    if (planet.id.isNull()) {
        return QStringLiteral("planet_id");
    }
    if (planet.name.trimmed().isEmpty()) {
        return QStringLiteral("name");
    }
    if (!std::isfinite(planet.semiMajorAxisMeters) ||
        planet.semiMajorAxisMeters <= 0.0) {
        return QStringLiteral("semi_major_axis_m");
    }
    switch (planet.shape) {
    case PlanetShape::sphere:
        if (planet.inverseFlattening != 0.0) {
            return QStringLiteral("inverse_flattening");
        }
        break;
    case PlanetShape::oblateSpheroid:
        if (!std::isfinite(planet.inverseFlattening) ||
            planet.inverseFlattening <= 1.0) {
            return QStringLiteral("inverse_flattening");
        }
        break;
    default:
        return QStringLiteral("shape_type");
    }
    if (planet.angularUnit != QStringLiteral("degree")) {
        return QStringLiteral("angular_unit");
    }
    if (planet.linearUnit != QStringLiteral("meter")) {
        return QStringLiteral("linear_unit");
    }
    if (planet.verticalDatumId.trimmed().isEmpty()) {
        return QStringLiteral("vertical_datum_id");
    }
    if (!std::isfinite(planet.seaLevelHeightMeters)) {
        return QStringLiteral("sea_level_height_m");
    }
    if (planet.crsDefinition.trimmed().isEmpty()) {
        return QStringLiteral("crs_definition");
    }
    if (planet.createdByTemplate &&
        planet.createdByTemplate->trimmed().isEmpty()) {
        return QStringLiteral("created_by_template");
    }
    return std::nullopt;
}

} // namespace world_architect::domain
