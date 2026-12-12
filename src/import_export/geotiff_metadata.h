#pragma once

#include <QString>

#include <variant>

namespace world_architect::import_export {

struct RasterDimensions {
    int columns;
    int rows;
    int bands;
    bool operator==(const RasterDimensions &) const = default;
};

enum class GeoTiffReadError { cannotRead };

using GeoTiffDimensions = std::variant<RasterDimensions, GeoTiffReadError>;

[[nodiscard]] GeoTiffDimensions readGeoTiffDimensions(const QString &path);

} // namespace world_architect::import_export
