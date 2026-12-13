#include "project_crs.h"
#include "project_manifest_store.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace world_architect;

namespace {

std::filesystem::path resourcesRoot() {
    const auto path = qEnvironmentVariable("WORLD_ARCHITECT_PROJ_RESOURCES");
    REQUIRE_FALSE(path.isEmpty());
    return std::filesystem::path(path.toStdWString());
}

} // namespace

TEST_CASE("The project WKT2 is parsed without replacing custom planet identity",
          "[project-crs]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory = root.filePath(QStringLiteral("自定义.wproj"));
    REQUIRE(QDir().mkpath(directory));
    REQUIRE(
        QFile::copy(QStringLiteral("project-manifest-v1.json"),
                    QDir(directory).filePath(QStringLiteral("project.json"))));

    const auto opened = storage::loadProjectManifest(directory);
    REQUIRE(std::holds_alternative<domain::ProjectManifest>(opened));
    const auto &planet = std::get<domain::ProjectManifest>(opened).planet;
    auto crs = geo::ProjectCrs::read(resourcesRoot(), planet);
    REQUIRE(std::holds_alternative<geo::ProjectCrs>(crs));
    const auto &projectCrs = std::get<geo::ProjectCrs>(crs);
    CHECK(projectCrs.planetId() ==
          QUuid(QStringLiteral("4f0a25c7-b124-4590-a882-98733a0a1771")));
    CHECK(projectCrs.wkt2() == planet.crsDefinition);
    CHECK(projectCrs.wkt2().contains(QStringLiteral("潮汐球")));
}

TEST_CASE("Invalid WKT2 and unavailable runtime have different diagnostics",
          "[project-crs]") {
    auto planet = domain::earthLikePlanet(
        QUuid(QStringLiteral("d24a6ae4-d248-478f-bc55-cc3dbdc07c8e")));
    REQUIRE(std::holds_alternative<geo::ProjectCrs>(
        geo::ProjectCrs::read(resourcesRoot(), planet)));

    SECTION("A truncated definition is rejected") {
        planet.crsDefinition.chop(8);
        const auto result = geo::ProjectCrs::read(resourcesRoot(), planet);
        REQUIRE(std::holds_alternative<geo::ProjectCrsError>(result));
        CHECK(std::get<geo::ProjectCrsError>(result).code ==
              geo::ProjectCrsErrorCode::invalidDefinition);
    }
    SECTION("An authority token is not a project WKT2 definition") {
        planet.crsDefinition = QStringLiteral("EPSG:4326");
        const auto result = geo::ProjectCrs::read(resourcesRoot(), planet);
        REQUIRE(std::holds_alternative<geo::ProjectCrsError>(result));
        CHECK(std::get<geo::ProjectCrsError>(result).code ==
              geo::ProjectCrsErrorCode::invalidDefinition);
    }
    SECTION("A missing packaged database is identified separately") {
        const QTemporaryDir root;
        REQUIRE(root.isValid());
        const auto result =
            geo::ProjectCrs::read(root.path().toStdWString(), planet);
        REQUIRE(std::holds_alternative<geo::ProjectCrsError>(result));
        const auto &error = std::get<geo::ProjectCrsError>(result);
        CHECK(error.code == geo::ProjectCrsErrorCode::runtimeUnavailable);
        CHECK(error.runtimeError == geo::ProjRuntimeError::databaseUnavailable);
    }
}

TEST_CASE(
    "Projection uses longitude latitude degrees and returns east north metres",
    "[axis-order]") {
    const auto earth = domain::earthLikePlanet(
        QUuid(QStringLiteral("d24a6ae4-d248-478f-bc55-cc3dbdc07c8e")));
    const auto source = geo::ProjectCrs::read(resourcesRoot(), earth);
    REQUIRE(std::holds_alternative<geo::ProjectCrs>(source));
    const auto position = geo::GeographicCoordinate::create(12.0, 55.0);
    REQUIRE(std::holds_alternative<geo::GeographicCoordinate>(position));
    const auto &point = std::get<geo::GeographicCoordinate>(position);
    const auto &crs = std::get<geo::ProjectCrs>(source);

    const auto projected = crs.project(point, QStringLiteral("EPSG:3857"));
    REQUIRE(std::holds_alternative<geo::ProjectedPosition>(projected));
    const auto metres = std::get<geo::ProjectedPosition>(projected);
    // Independent spherical Mercator control using R=6378137 m.
    CHECK_THAT(metres.eastingMeters,
               Catch::Matchers::WithinAbs(1335833.8895192828, 1e-5));
    CHECK_THAT(metres.northingMeters,
               Catch::Matchers::WithinAbs(7361866.113051188, 1e-5));
    CHECK(std::get<geo::CrsTransformError>(
              crs.project(point, QStringLiteral("EPSG:4326"))) ==
          geo::CrsTransformError::invalidTarget);
}

TEST_CASE("Projected US survey feet are converted to metres by axis",
          "[axis-order]") {
    auto earth = domain::earthLikePlanet(
        QUuid(QStringLiteral("d24a6ae4-d248-478f-bc55-cc3dbdc07c8e")));
    earth.crsDefinition = QString::fromUtf8(R"wkt(GEOGCRS["NAD83",
        DATUM["North American Datum 1983",ELLIPSOID["GRS 1980",6378137,298.257222101,LENGTHUNIT["metre",1]]],
        PRIMEM["Greenwich",0,ANGLEUNIT["degree",0.0174532925199433]],CS[ellipsoidal,2],
        AXIS["latitude",north,ORDER[1],ANGLEUNIT["degree",0.0174532925199433]],
        AXIS["longitude",east,ORDER[2],ANGLEUNIT["degree",0.0174532925199433]],ID["EPSG",4269]])wkt");
    const auto source = geo::ProjectCrs::read(resourcesRoot(), earth);
    REQUIRE(std::holds_alternative<geo::ProjectCrs>(source));
    const auto origin = geo::GeographicCoordinate::create(-120.5, 36.5);
    REQUIRE(std::holds_alternative<geo::GeographicCoordinate>(origin));
    const auto projected = std::get<geo::ProjectCrs>(source).project(
        std::get<geo::GeographicCoordinate>(origin),
        QStringLiteral("EPSG:2227"));
    REQUIRE(std::holds_alternative<geo::ProjectedPosition>(projected));
    const auto metres = std::get<geo::ProjectedPosition>(projected);
    // The false origin is (6561666.667, 1640416.667) US survey feet.
    CHECK_THAT(metres.eastingMeters,
               Catch::Matchers::WithinAbs(2000000.0001016, 0.01));
    CHECK_THAT(metres.northingMeters,
               Catch::Matchers::WithinAbs(500000.0001016, 0.01));
}
