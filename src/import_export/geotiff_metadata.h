#pragma once

#include <QString>

#include <optional>
#include <variant>

namespace world_architect::import_export {

struct RasterDimensions {
    int columns;
    int rows;
    int bands;
    bool operator==(const RasterDimensions &) const = default;
};

struct GeoTiffMetadata {
    RasterDimensions dimensions;
    std::optional<QString> horizontalCrsWkt;
};

enum class GeoTiffReadError { cannotRead, invalidSpatialReference };

using GeoTiffReadResult = std::variant<GeoTiffMetadata, GeoTiffReadError>;

[[nodiscard]] GeoTiffReadResult readGeoTiffMetadata(const QString &path);

} // namespace world_architect::import_export
