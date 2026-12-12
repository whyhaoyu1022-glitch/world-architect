#include "project_crs.h"
#include "project_manifest_store.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <catch2/catch_test_macros.hpp>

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
