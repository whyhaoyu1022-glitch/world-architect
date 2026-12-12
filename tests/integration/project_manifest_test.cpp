#include "project_manifest_store.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QTemporaryDir>

#include <Windows.h>

#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <memory>

namespace {

using namespace world_architect::domain;
using namespace world_architect::storage;

ProjectManifest defaultManifest() {
    return {
        .id = QUuid(QStringLiteral("d24a6ae4-d248-478f-bc55-cc3dbdc07c8e")),
        .name = QStringLiteral("新世界"),
        .applicationVersion = QStringLiteral("0.1.0-alpha"),
        .planet = earthLikePlanet(
            QUuid(QStringLiteral("a112b02d-07c0-4d23-96a4-7886833df2ba"))),
    };
}

QString manifestPath(const QString &directory) {
    return QDir(directory).filePath(QStringLiteral("project.json"));
}

QByteArray readBytes(const QString &path) {
    QFile file(path);
    REQUIRE(file.open(QIODevice::ReadOnly));
    const auto bytes = file.readAll();
    REQUIRE(file.error() == QFileDevice::NoError);
    return bytes;
}

void writeBytes(const QString &path, const QByteArray &bytes) {
    QFile file(path);
    REQUIRE(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    REQUIRE(file.write(bytes) == bytes.size());
    REQUIRE(file.flush());
}

QByteArray fixtureBytes() {
    return readBytes(QStringLiteral("project-manifest-v1.json"));
}

QJsonObject fixtureObject() {
    return QJsonDocument::fromJson(fixtureBytes()).object();
}

ProjectManifest readManifest(const QString &directory) {
    const auto result = loadProjectManifest(directory);
    REQUIRE(std::holds_alternative<ProjectManifest>(result));
    return std::get<ProjectManifest>(result);
}

void checkError(const ManifestError &error, ManifestErrorCode code,
                const QString &field) {
    CHECK(error.code == code);
    CHECK(error.field == field);
}

} // namespace

TEST_CASE("The default manifest round-trips in a Unicode project container",
          "[manifest-default]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory =
        root.filePath(QStringLiteral("地区数据/初始世界.wproj"));
    const auto original = defaultManifest();
    REQUIRE_FALSE(saveProjectManifest(directory, original).has_value());
    REQUIRE(QFile::exists(manifestPath(directory)));

    const auto reopened = readManifest(directory);
    CHECK(reopened == original);
    CHECK(reopened.schemaVersion == 1);
    CHECK(reopened.id != reopened.planet.id);
    CHECK(reopened.name == QStringLiteral("新世界"));
    CHECK(reopened.planet.name == QStringLiteral("类地星球"));
    CHECK(reopened.planet.semiMajorAxisMeters == 6378137.0);
    CHECK(reopened.planet.inverseFlattening == 298.257223563);
    CHECK(reopened.planet.verticalDatumId == QStringLiteral("wgs84_ellipsoid"));
    CHECK(reopened.planet.crsDefinition.contains(
        QStringLiteral("World Geodetic System 1984")));
}

TEST_CASE("The independent v1 document decodes without applying a template",
          "[manifest-default]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory = root.filePath(QStringLiteral("独立样例.wproj"));
    REQUIRE(QDir().mkpath(directory));
    const auto bytes = fixtureBytes();
    writeBytes(manifestPath(directory), bytes);

    const auto manifest = readManifest(directory);
    CHECK(manifest.id ==
          QUuid(QStringLiteral("c4b86461-8ed2-498b-843a-9facf4cc1660")));
    CHECK(manifest.name == QStringLiteral("远海测绘"));
    CHECK(manifest.applicationVersion == QStringLiteral("0.1.0-alpha.3"));
    CHECK(manifest.schemaVersion == 1);
    CHECK(manifest.planet.id ==
          QUuid(QStringLiteral("4f0a25c7-b124-4590-a882-98733a0a1771")));
    CHECK(manifest.planet.name == QStringLiteral("潮汐星"));
    CHECK(manifest.planet.shape == PlanetShape::sphere);
    CHECK(manifest.planet.semiMajorAxisMeters == 3456789.125);
    CHECK(manifest.planet.inverseFlattening == 0.0);
    CHECK(manifest.planet.angularUnit == QStringLiteral("degree"));
    CHECK(manifest.planet.linearUnit == QStringLiteral("meter"));
    CHECK(manifest.planet.verticalDatumId == QStringLiteral("survey_zero_v2"));
    CHECK(manifest.planet.seaLevelHeightMeters == -18.25);
    CHECK(manifest.planet.crsDefinition.startsWith(
        QStringLiteral("GEOGCRS[\"潮汐星\",\n  DATUM")));
    CHECK(manifest.planet.createdByTemplate == QStringLiteral("survey_import"));
    CHECK(readBytes(manifestPath(directory)) == bytes);
}

TEST_CASE("Custom shapes keep supplied parameters and WKT2 text",
          "[manifest-custom]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory = root.filePath(QStringLiteral("群岛.wproj"));
    auto manifest = defaultManifest();
    manifest.planet.name = QStringLiteral("群岛行星");
    manifest.planet.semiMajorAxisMeters = 7123456.75;
    manifest.planet.verticalDatumId = QStringLiteral("archipelago_waterline");
    manifest.planet.seaLevelHeightMeters = -21.125;
    manifest.planet.createdByTemplate.reset();
    const auto crsStart =
        QStringLiteral("GEOGCRS[\"群岛\", \n  DATUM[\"本地基准\", "
                       "ELLIPSOID[\"群岛\",7123456.75,");
    const auto crsEnd =
        QStringLiteral(",LENGTHUNIT[\"metre\",1]]],PRIMEM[\"本初子午线\",0,"
                       "ANGLEUNIT[\"degree\",0.0174532925199433]],"
                       "CS[ellipsoidal,2],AXIS[\"latitude\",north,ORDER[1],"
                       "ANGLEUNIT[\"degree\",0.0174532925199433]],"
                       "AXIS[\"longitude\",east,ORDER[2],ANGLEUNIT[\"degree\","
                       "0.0174532925199433]]] \n");

    SECTION("Sphere") {
        manifest.planet.shape = PlanetShape::sphere;
        manifest.planet.inverseFlattening = 0.0;
        manifest.planet.crsDefinition = crsStart + QStringLiteral("0") + crsEnd;
    }
    SECTION("Oblate spheroid") {
        manifest.planet.shape = PlanetShape::oblateSpheroid;
        manifest.planet.inverseFlattening = 247.125;
        manifest.planet.crsDefinition =
            crsStart + QStringLiteral("247.125") + crsEnd;
    }
    REQUIRE_FALSE(saveProjectManifest(directory, manifest).has_value());
    CHECK(readManifest(directory) == manifest);
}

TEST_CASE("Invalid model values fail before creating a manifest",
          "[manifest-custom]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory = root.filePath(QStringLiteral("invalid.wproj"));
    auto manifest = defaultManifest();
    QString field;
    auto code = ManifestErrorCode::invalidFieldValue;

    SECTION("Non-finite radius") {
        manifest.planet.semiMajorAxisMeters =
            std::numeric_limits<double>::infinity();
        field = QStringLiteral("planet.semi_major_axis_m");
    }
    SECTION("Non-finite sea level") {
        manifest.planet.seaLevelHeightMeters =
            std::numeric_limits<double>::quiet_NaN();
        field = QStringLiteral("planet.sea_level_height_m");
    }
    SECTION("Unsupported in-memory schema version") {
        manifest.schemaVersion = 0;
        field = QStringLiteral("schema_version");
        code = ManifestErrorCode::unsupportedSchema;
    }
    const auto error = saveProjectManifest(directory, manifest);
    REQUIRE(error.has_value());
    checkError(*error, code, field);
    CHECK_FALSE(QFile::exists(directory));
}

TEST_CASE(
    "Invalid documents report the failing field and keep the original bytes",
    "[manifest-invalid]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory = root.filePath(QStringLiteral("rejected.wproj"));
    REQUIRE(QDir().mkpath(directory));
    const auto path = manifestPath(directory);
    auto json = fixtureObject();
    auto planet = json.value(QStringLiteral("planet")).toObject();
    QByteArray bytes;
    ManifestErrorCode code = ManifestErrorCode::invalidFieldValue;
    QString field;

    SECTION("Malformed JSON") {
        bytes = "{\"schema_version\":";
        code = ManifestErrorCode::invalidJson;
    }
    SECTION("Wrong field type") {
        planet[QStringLiteral("semi_major_axis_m")] = QStringLiteral("3456789");
        code = ManifestErrorCode::invalidFieldType;
        field = QStringLiteral("planet.semi_major_axis_m");
    }
    SECTION("Missing required field") {
        planet.remove(QStringLiteral("vertical_datum_id"));
        code = ManifestErrorCode::missingField;
        field = QStringLiteral("planet.vertical_datum_id");
    }
    SECTION("Missing schema version") {
        json.remove(QStringLiteral("schema_version"));
        code = ManifestErrorCode::missingField;
        field = QStringLiteral("schema_version");
    }
    SECTION("Schema version has to be an integer value") {
        json[QStringLiteral("schema_version")] = 1.5;
        code = ManifestErrorCode::invalidFieldType;
        field = QStringLiteral("schema_version");
    }
    SECTION(
        "Unsupported schema version is rejected before v1 fields are read") {
        json[QStringLiteral("schema_version")] = 2;
        json.remove(QStringLiteral("app_version"));
        code = ManifestErrorCode::unsupportedSchema;
        field = QStringLiteral("schema_version");
    }
    SECTION("Invalid UUID representation") {
        planet[QStringLiteral("planet_id")] =
            QStringLiteral("4f0a25c7-b124-4590-a882-98733a0a1771-extra");
        field = QStringLiteral("planet.planet_id");
    }
    SECTION("Unsupported linear unit") {
        planet[QStringLiteral("linear_unit")] = QStringLiteral("kilometer");
        field = QStringLiteral("planet.linear_unit");
    }
    SECTION("Unknown planet shape") {
        planet[QStringLiteral("shape_type")] = QStringLiteral("triaxial");
        field = QStringLiteral("planet.shape_type");
    }
    SECTION("Optional fields still have a type contract") {
        planet[QStringLiteral("created_by_template")] = QJsonValue::Null;
        code = ManifestErrorCode::invalidFieldType;
        field = QStringLiteral("planet.created_by_template");
    }
    if (bytes.isEmpty()) {
        json[QStringLiteral("planet")] = planet;
        bytes = QJsonDocument(json).toJson();
    }
    writeBytes(path, bytes);
    const auto result = loadProjectManifest(directory);
    REQUIRE(std::holds_alternative<ManifestError>(result));
    checkError(std::get<ManifestError>(result), code, field);
    CHECK(readBytes(path) == bytes);
}

TEST_CASE("Updating a valid manifest retains unknown v1 members",
          "[manifest-atomic]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory = root.filePath(QStringLiteral("update.wproj"));
    REQUIRE(QDir().mkpath(directory));
    const auto path = manifestPath(directory);
    const auto bytes = fixtureBytes();
    writeBytes(path, bytes);

    auto amended = readManifest(directory);
    amended.name = QStringLiteral("更新后的测绘");
    amended.planet.createdByTemplate.reset();
    REQUIRE_FALSE(saveProjectManifest(directory, amended).has_value());
    CHECK(readManifest(directory) == amended);
    const auto updated = QJsonDocument::fromJson(readBytes(path)).object();
    const auto original = QJsonDocument::fromJson(bytes).object();
    CHECK(updated.value(QStringLiteral("fixture_extension")) ==
          original.value(QStringLiteral("fixture_extension")));
    const auto planet = updated.value(QStringLiteral("planet")).toObject();
    CHECK(planet.value(QStringLiteral("survey_epoch")).toString() ==
          QStringLiteral("independent-field"));
    CHECK_FALSE(planet.contains(QStringLiteral("created_by_template")));
}

TEST_CASE("Saving refuses a manifest with an unsupported or missing version",
          "[manifest-atomic]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory = root.filePath(QStringLiteral("protected.wproj"));
    REQUIRE(QDir().mkpath(directory));
    const auto path = manifestPath(directory);
    auto json = fixtureObject();
    auto code = ManifestErrorCode::unsupportedSchema;

    SECTION("Future version") { json[QStringLiteral("schema_version")] = 2; }
    SECTION("Older version") { json[QStringLiteral("schema_version")] = 0; }
    SECTION("No schema version") {
        json.remove(QStringLiteral("schema_version"));
        code = ManifestErrorCode::missingField;
    }
    const auto original = QJsonDocument(json).toJson();
    writeBytes(path, original);
    const auto error = saveProjectManifest(directory, defaultManifest());
    REQUIRE(error.has_value());
    checkError(*error, code, QStringLiteral("schema_version"));
    CHECK(readBytes(path) == original);
}

TEST_CASE("A failed Windows replacement leaves the original bytes readable",
          "[manifest-atomic]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory =
        root.filePath(QStringLiteral("failed-replace.wproj"));
    REQUIRE(QDir().mkpath(directory));
    const auto path = manifestPath(directory);
    const auto bytes = fixtureBytes();
    writeBytes(path, bytes);
    const auto original = readManifest(directory);
    auto amended = original;
    amended.name = QStringLiteral("尚未提交");

    {
        const auto nativePath = QDir::toNativeSeparators(path).toStdWString();
        // Keep reads and temporary writes possible while refusing replacement
        // of the destination.
        const auto handle =
            CreateFileW(nativePath.c_str(), GENERIC_READ,
                        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        REQUIRE(handle != INVALID_HANDLE_VALUE);
        const std::unique_ptr<void, decltype(&CloseHandle)> guard(handle,
                                                                  &CloseHandle);
        const auto error = saveProjectManifest(directory, amended);
        REQUIRE(error.has_value());
        checkError(*error, ManifestErrorCode::commitFailed, {});
        CHECK(readBytes(path) == bytes);
        CHECK(readManifest(directory) == original);
    }

    REQUIRE_FALSE(saveProjectManifest(directory, amended).has_value());
    CHECK(readManifest(directory) == amended);
}

TEST_CASE("A cooperating writer holds the save lock", "[manifest-atomic]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory = root.filePath(QStringLiteral("busy.wproj"));
    REQUIRE_FALSE(
        saveProjectManifest(directory, defaultManifest()).has_value());
    const auto path = manifestPath(directory);
    const auto original = readBytes(path);
    QLockFile lock(path + QStringLiteral(".lock"));
    REQUIRE(lock.tryLock(0));

    auto updated = defaultManifest();
    updated.name = QStringLiteral("另一个写入者");
    const auto error = saveProjectManifest(directory, updated);
    REQUIRE(error.has_value());
    checkError(*error, ManifestErrorCode::busy, {});
    CHECK(readBytes(path) == original);
}

TEST_CASE("Saving manifests keeps the previous version independently readable",
          "[manifest-backup]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory = root.filePath(QStringLiteral("备份.wproj"));
    const auto path = manifestPath(directory);
    const QDir backups(QDir(directory).filePath(QStringLiteral("backups")));
    const auto original = defaultManifest();
    REQUIRE_FALSE(saveProjectManifest(directory, original).has_value());
    CHECK_FALSE(backups.exists());

    // Formatting from an external editor must survive in the backup bytes.
    const auto previous = QByteArray("\n") + readBytes(path);
    writeBytes(path, previous);
    auto second = original;
    second.name = QStringLiteral("第二版");
    REQUIRE_FALSE(saveProjectManifest(directory, second).has_value());
    CHECK(readManifest(directory) == second);

    const auto snapshots = backups.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    REQUIRE(snapshots.size() == 1);
    const auto snapshot = backups.filePath(snapshots.first());
    CHECK(readBytes(manifestPath(snapshot)) == previous);
    CHECK(readManifest(snapshot) == original);

    REQUIRE_FALSE(saveProjectManifest(directory, second).has_value());
    CHECK(backups.entryList(QDir::Dirs | QDir::NoDotAndDotDot) == snapshots);
}

TEST_CASE("An unavailable backup directory protects the current version",
          "[manifest-backup]") {
    const QTemporaryDir root;
    REQUIRE(root.isValid());
    const auto directory = root.filePath(QStringLiteral("unavailable.wproj"));
    const auto original = defaultManifest();
    REQUIRE_FALSE(saveProjectManifest(directory, original).has_value());
    const auto path = manifestPath(directory);
    const auto previous = readBytes(path);
    writeBytes(QDir(directory).filePath(QStringLiteral("backups")), "blocked");

    auto second = original;
    second.name = QStringLiteral("无法备份");
    const auto error = saveProjectManifest(directory, second);
    REQUIRE(error.has_value());
    checkError(*error, ManifestErrorCode::writeFailed,
               QStringLiteral("backups"));
    CHECK(readBytes(path) == previous);
    CHECK(readManifest(directory) == original);
}

int main(int argc, char *argv[]) {
    QCoreApplication application(argc, argv);
    return Catch::Session().run(argc, argv);
}
