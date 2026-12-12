#pragma once

#include <QString>

#include <array>
#include <optional>
#include <variant>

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
};

enum class GeoTiffReadError { cannotRead, invalidSpatialReference };

using GeoTiffReadResult = std::variant<GeoTiffMetadata, GeoTiffReadError>;

[[nodiscard]] GeoTiffReadResult readGeoTiffMetadata(const QString &path);

} // namespace world_architect::import_export
