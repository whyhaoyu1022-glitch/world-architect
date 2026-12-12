#pragma once
#include "geotiff_metadata.h"
#include <functional>
#include <span>

namespace world_architect::import_export {

struct ExportBlock {
    int column;
    int row;
    int width;
    int height;
};

using ReadExportBlock =
    std::function<bool(ExportBlock, std::span<RasterSample>)>;

enum class ExportResult {
    success,
    invalidMetadata,
    invalidSample,
    sourceFailed,
    destinationFailed
};

[[nodiscard]] ExportResult exportGeoTiff(const QString &path,
                                         const GeoTiffMetadata &metadata,
                                         const ReadExportBlock &read);
} // namespace world_architect::import_export
