#pragma once

#include <QString>

#include <array>
#include <optional>
#include <variant>
#include <vector>

namespace world_architect::import_export {

struct RasterDimensions {
    int columns;
    int rows;
    int bands;
    bool operator==(const RasterDimensions &) const = default;
};

struct RasterAffine {
    std::array<double, 6> coefficients;

    [[nodiscard]] double columnResolution() const;
    [[nodiscard]] double rowResolution() const;
};

struct RasterElevationUnit {
    QString source;
    std::optional<double> metersPerUnit;
};

struct GeoTiffMetadata {
    RasterDimensions dimensions;
    std::optional<QString> crsWkt;
    std::optional<RasterAffine> affine;
    RasterElevationUnit elevationUnit;
    std::optional<double> noData;
};

struct RasterSample {
    std::optional<double> value;
};

struct RasterTile {
    int columnOffset;
    int rowOffset;
    int columns;
    int rows;
    std::vector<double> values;
};

enum class GeoTiffReadError {
    cannotRead,
    invalidSpatialReference,
    outsideRaster
};

using GeoTiffReadResult = std::variant<GeoTiffMetadata, GeoTiffReadError>;
using GeoTiffSampleResult = std::variant<RasterSample, GeoTiffReadError>;
using GeoTiffTileResult = std::variant<RasterTile, GeoTiffReadError>;

void configureGeoTiffRuntime(const QString &resourcesRoot);
[[nodiscard]] std::optional<QString> parseDemCrs(const QString &wkt);
[[nodiscard]] GeoTiffReadResult readGeoTiffMetadata(const QString &path);
[[nodiscard]] GeoTiffSampleResult readGeoTiffSample(const QString &path,
                                                    int column, int row);
[[nodiscard]] GeoTiffTileResult readGeoTiffTile(const QString &path,
                                                int tileColumn, int tileRow);

} // namespace world_architect::import_export
