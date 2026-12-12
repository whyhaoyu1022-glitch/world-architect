#include "project_manifest_store.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QSaveFile>
#include <QTemporaryDir>

#include <cmath>
#include <utility>

namespace world_architect::storage {
namespace {

using domain::PlanetShape;
using domain::ProjectManifest;
using domain::projectSchemaVersion;

bool hasProjectSuffix(const QString &directory) {
    return QDir::cleanPath(directory).endsWith(QStringLiteral(".wproj"),
                                               Qt::CaseInsensitive);
}

using JsonReadResult = std::variant<QJsonObject, ManifestError>;

JsonReadResult readJson(const QString &path, QByteArray *source = nullptr) {
    const QFileInfo info(path);
    if (!info.isFile() || info.isSymLink()) {
        return ManifestError{ManifestErrorCode::readFailed, {}};
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return ManifestError{ManifestErrorCode::readFailed, {}};
    }
    const auto bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        return ManifestError{ManifestErrorCode::readFailed, {}};
    }

    const auto document = QJsonDocument::fromJson(bytes);
    if (!document.isObject()) {
        return ManifestError{ManifestErrorCode::invalidJson, {}};
    }
    if (source) {
        *source = bytes;
    }
    return document.object();
}

class FieldReader {
  public:
    explicit FieldReader(const QJsonObject &object, QString prefix = {})
        : object_(object), prefix_(std::move(prefix)) {}

    QJsonValue read(const char *key, QJsonValue::Type type) {
        const QLatin1StringView field(key);
        const auto value = object_.value(field);
        if (!error_) {
            if (value.isUndefined()) {
                error_ = ManifestError{ManifestErrorCode::missingField,
                                       prefix_ + field};
            } else if (value.type() != type) {
                error_ = ManifestError{ManifestErrorCode::invalidFieldType,
                                       prefix_ + field};
            }
        }
        return value;
    }

    QString text(const char *key) {
        return read(key, QJsonValue::String).toString();
    }
    double number(const char *key) {
        return read(key, QJsonValue::Double).toDouble();
    }

    [[nodiscard]] const std::optional<ManifestError> &error() const {
        return error_;
    }

  private:
    const QJsonObject &object_;
    QString prefix_;
    std::optional<ManifestError> error_;
};

QUuid parseUuid(const QString &text) {
    const auto id = QUuid::fromString(text);
    if (id.toString(QUuid::WithoutBraces).compare(text, Qt::CaseInsensitive) !=
        0) {
        return {};
    }
    return id;
}

ManifestReadResult decode(const QJsonObject &json) {
    FieldReader root(json);
    const double version = root.number("schema_version");
    if (root.error()) {
        return *root.error();
    }
    if (!std::isfinite(version) || std::trunc(version) != version) {
        return ManifestError{ManifestErrorCode::invalidFieldType,
                             QStringLiteral("schema_version")};
    }
    if (version != projectSchemaVersion) {
        return ManifestError{ManifestErrorCode::unsupportedSchema,
                             QStringLiteral("schema_version")};
    }

    ProjectManifest manifest;
    manifest.id = parseUuid(root.text("project_id"));
    manifest.name = root.text("name");
    manifest.applicationVersion = root.text("app_version");
    const auto planetJson = root.read("planet", QJsonValue::Object).toObject();
    if (root.error()) {
        return *root.error();
    }

    FieldReader planet(planetJson, QStringLiteral("planet."));
    auto &definition = manifest.planet;
    definition.id = parseUuid(planet.text("planet_id"));
    definition.name = planet.text("name");
    const auto shape = planet.text("shape_type");
    definition.semiMajorAxisMeters = planet.number("semi_major_axis_m");
    definition.inverseFlattening = planet.number("inverse_flattening");
    definition.angularUnit = planet.text("angular_unit");
    definition.linearUnit = planet.text("linear_unit");
    definition.verticalDatumId = planet.text("vertical_datum_id");
    definition.seaLevelHeightMeters = planet.number("sea_level_height_m");
    definition.crsDefinition = planet.text("crs_definition");
    if (planetJson.contains(QStringLiteral("created_by_template"))) {
        definition.createdByTemplate = planet.text("created_by_template");
    }
    if (planet.error()) {
        return *planet.error();
    }
    if (shape == QStringLiteral("sphere")) {
        definition.shape = PlanetShape::sphere;
    } else if (shape == QStringLiteral("oblate_spheroid")) {
        definition.shape = PlanetShape::oblateSpheroid;
    } else {
        return ManifestError{ManifestErrorCode::invalidFieldValue,
                             QStringLiteral("planet.shape_type")};
    }
    if (const auto field = domain::invalidManifestField(manifest)) {
        return ManifestError{ManifestErrorCode::invalidFieldValue, *field};
    }
    return manifest;
}

QByteArray encode(QJsonObject root, const ProjectManifest &manifest) {
    const auto &definition = manifest.planet;
    auto planet = root.value(QStringLiteral("planet")).toObject();
    planet[QStringLiteral("planet_id")] =
        definition.id.toString(QUuid::WithoutBraces);
    planet[QStringLiteral("name")] = definition.name;
    planet[QStringLiteral("shape_type")] =
        definition.shape == PlanetShape::sphere
            ? QStringLiteral("sphere")
            : QStringLiteral("oblate_spheroid");
    planet[QStringLiteral("semi_major_axis_m")] =
        definition.semiMajorAxisMeters;
    planet[QStringLiteral("inverse_flattening")] = definition.inverseFlattening;
    planet[QStringLiteral("angular_unit")] = definition.angularUnit;
    planet[QStringLiteral("linear_unit")] = definition.linearUnit;
    planet[QStringLiteral("vertical_datum_id")] = definition.verticalDatumId;
    planet[QStringLiteral("sea_level_height_m")] =
        definition.seaLevelHeightMeters;
    planet[QStringLiteral("crs_definition")] = definition.crsDefinition;
    if (definition.createdByTemplate) {
        planet[QStringLiteral("created_by_template")] =
            *definition.createdByTemplate;
    } else {
        planet.remove(QStringLiteral("created_by_template"));
    }
    root[QStringLiteral("project_id")] =
        manifest.id.toString(QUuid::WithoutBraces);
    root[QStringLiteral("name")] = manifest.name;
    root[QStringLiteral("app_version")] = manifest.applicationVersion;
    root[QStringLiteral("schema_version")] = manifest.schemaVersion;
    root[QStringLiteral("planet")] = planet;
    return QJsonDocument(root).toJson();
}

std::optional<ManifestError> writeAtomically(const QString &path,
                                             const QByteArray &bytes) {
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        return ManifestError{ManifestErrorCode::writeFailed, {}};
    }
    if (file.write(bytes) != bytes.size()) {
        file.cancelWriting();
        return ManifestError{ManifestErrorCode::writeFailed, {}};
    }
    if (!file.commit()) {
        return ManifestError{ManifestErrorCode::commitFailed, {}};
    }
    return std::nullopt;
}

} // namespace

ManifestReadResult loadProjectManifest(const QString &projectDirectory) {
    if (!hasProjectSuffix(projectDirectory)) {
        return ManifestError{ManifestErrorCode::invalidContainer, {}};
    }
    const auto json =
        readJson(QDir(projectDirectory)
                     .absoluteFilePath(QStringLiteral("project.json")));
    if (const auto *error = std::get_if<ManifestError>(&json)) {
        return *error;
    }
    return decode(std::get<QJsonObject>(json));
}

std::optional<ManifestError>
saveProjectManifest(const QString &projectDirectory,
                    const ProjectManifest &manifest) {
    if (manifest.schemaVersion != projectSchemaVersion) {
        return ManifestError{ManifestErrorCode::unsupportedSchema,
                             QStringLiteral("schema_version")};
    }
    if (const auto field = domain::invalidManifestField(manifest)) {
        return ManifestError{ManifestErrorCode::invalidFieldValue, *field};
    }
    if (!hasProjectSuffix(projectDirectory)) {
        return ManifestError{ManifestErrorCode::invalidContainer, {}};
    }
    const QDir directory(projectDirectory);
    if (!QDir().mkpath(directory.absolutePath())) {
        return ManifestError{ManifestErrorCode::writeFailed, {}};
    }
    const auto path =
        directory.absoluteFilePath(QStringLiteral("project.json"));
    QLockFile lock(path + QStringLiteral(".lock"));
    if (!lock.tryLock(0)) {
        return ManifestError{lock.error() == QLockFile::LockFailedError
                                 ? ManifestErrorCode::busy
                                 : ManifestErrorCode::writeFailed,
                             {}};
    }

    QJsonObject root;
    std::optional<QTemporaryDir> backup;
    const QFileInfo existing(path);
    if (existing.exists() || existing.isSymLink()) {
        QByteArray previousBytes;
        auto json = readJson(path, &previousBytes);
        if (const auto *error = std::get_if<ManifestError>(&json)) {
            return *error;
        }
        root = std::get<QJsonObject>(std::move(json));
        const auto decoded = decode(root);
        if (const auto *error = std::get_if<ManifestError>(&decoded)) {
            return *error;
        }
        const auto &previousManifest = std::get<ProjectManifest>(decoded);
        if (previousManifest.id != manifest.id) {
            return ManifestError{ManifestErrorCode::projectIdMismatch,
                                 QStringLiteral("project_id")};
        }
        if (previousManifest == manifest) {
            return std::nullopt;
        }

        const QString backups = directory.filePath(QStringLiteral("backups"));
        const QFileInfo backupsInfo(backups);
        if (backupsInfo.isSymLink() || !QDir().mkpath(backups)) {
            return ManifestError{ManifestErrorCode::writeFailed,
                                 QStringLiteral("backups")};
        }
        const auto timestamp = QDateTime::currentDateTimeUtc().toString(
            QStringLiteral("yyyyMMdd-HHmmss-zzz"));
        backup.emplace(QDir(backups).filePath(timestamp +
                                              QStringLiteral("-XXXXXX.wproj")));
        if (!backup->isValid()) {
            return ManifestError{ManifestErrorCode::writeFailed,
                                 QStringLiteral("backups")};
        }
        if (const auto error = writeAtomically(
                backup->filePath(QStringLiteral("project.json")),
                previousBytes)) {
            return ManifestError{error->code, QStringLiteral("backups")};
        }
    }

    if (const auto error =
            writeAtomically(path, encode(std::move(root), manifest))) {
        return error;
    }
    if (backup) {
        backup->setAutoRemove(false);
    }
    return std::nullopt;
}

} // namespace world_architect::storage
