#include "planet_definition.h"
#include "project_manifest.h"

#include <catch2/catch_test_macros.hpp>

#include <limits>

using namespace world_architect::domain;

TEST_CASE("The Earth-like template has explicit geodetic parameters") {
    const QUuid id(QStringLiteral("120a6dd7-796d-41ff-a891-3c169be904eb"));
    const auto planet = earthLikePlanet(id);

    CHECK_FALSE(invalidPlanetField(planet).has_value());
    CHECK(planet.id == id);
    CHECK(planet.name == QStringLiteral("类地星球"));
    CHECK(planet.shape == PlanetShape::oblateSpheroid);
    CHECK(planet.semiMajorAxisMeters == 6378137.0);
    CHECK(planet.inverseFlattening == 298.257223563);
    CHECK(planet.angularUnit == QStringLiteral("degree"));
    CHECK(planet.linearUnit == QStringLiteral("meter"));
    CHECK(planet.verticalDatumId == QStringLiteral("wgs84_ellipsoid"));
    CHECK(planet.seaLevelHeightMeters == 0.0);
    CHECK(
        planet.crsDefinition.startsWith(QStringLiteral("GEOGCRS[\"WGS 84\"")));
    CHECK(planet.createdByTemplate == QStringLiteral("earth_like"));
}

TEST_CASE("Planet validation identifies invalid geodetic fields") {
    auto planet = earthLikePlanet(
        QUuid(QStringLiteral("120a6dd7-796d-41ff-a891-3c169be904eb")));
    const auto infinity = std::numeric_limits<double>::infinity();
    const auto nan = std::numeric_limits<double>::quiet_NaN();

    SECTION("Radius or semi-major axis must be positive and finite") {
        for (const auto value : {0.0, -1.0, infinity, nan}) {
            CAPTURE(value);
            planet.semiMajorAxisMeters = value;
            CHECK(invalidPlanetField(planet) ==
                  QStringLiteral("semi_major_axis_m"));
        }
    }
    SECTION("A sphere uses zero while an oblate spheroid requires finite "
            "flattening above one") {
        for (const auto value : {0.0, 1.0, -2.0, infinity, nan}) {
            CAPTURE(value);
            planet.inverseFlattening = value;
            CHECK(invalidPlanetField(planet) ==
                  QStringLiteral("inverse_flattening"));
        }
        planet.shape = PlanetShape::sphere;
        for (const auto value : {0.5, 298.0, infinity, nan}) {
            CAPTURE(value);
            planet.inverseFlattening = value;
            CHECK(invalidPlanetField(planet) ==
                  QStringLiteral("inverse_flattening"));
        }
        planet.inverseFlattening = 0.0;
        CHECK_FALSE(invalidPlanetField(planet).has_value());
    }
    SECTION("Sea level must be finite") {
        for (const auto value : {infinity, -infinity, nan}) {
            CAPTURE(value);
            planet.seaLevelHeightMeters = value;
            CHECK(invalidPlanetField(planet) ==
                  QStringLiteral("sea_level_height_m"));
        }
    }
    SECTION("Identity, units, vertical datum and CRS are explicit") {
        auto invalid = planet;
        invalid.id = {};
        CHECK(invalidPlanetField(invalid) == QStringLiteral("planet_id"));
        invalid = planet;
        invalid.angularUnit = QStringLiteral("radian");
        CHECK(invalidPlanetField(invalid) == QStringLiteral("angular_unit"));
        invalid = planet;
        invalid.linearUnit = QStringLiteral("kilometer");
        CHECK(invalidPlanetField(invalid) == QStringLiteral("linear_unit"));
        invalid = planet;
        invalid.verticalDatumId.clear();
        CHECK(invalidPlanetField(invalid) ==
              QStringLiteral("vertical_datum_id"));
        invalid = planet;
        invalid.crsDefinition.clear();
        CHECK(invalidPlanetField(invalid) == QStringLiteral("crs_definition"));
    }
}

TEST_CASE(
    "Project manifest validation identifies project and nested planet fields") {
    ProjectManifest manifest{
        .id = QUuid(QStringLiteral("227d2154-54ee-4dd9-bf5d-2aa3af7650f0")),
        .name = QStringLiteral("测试项目"),
        .applicationVersion = QStringLiteral("0.1.0-alpha"),
        .planet = earthLikePlanet(
            QUuid(QStringLiteral("120a6dd7-796d-41ff-a891-3c169be904eb"))),
    };
    CHECK_FALSE(invalidManifestField(manifest).has_value());
    SECTION("The project has an independent identifier") {
        manifest.id = {};
        CHECK(invalidManifestField(manifest) == QStringLiteral("project_id"));
    }
    SECTION("Nested errors point to the planet field") {
        manifest.planet.id = {};
        CHECK(invalidManifestField(manifest) ==
              QStringLiteral("planet.planet_id"));
    }
    SECTION("Schema version is independent of the application version") {
        manifest.schemaVersion = 2;
        CHECK(invalidManifestField(manifest) ==
              QStringLiteral("schema_version"));
    }
}
