#include "geotiff_export.h"
#include "gdal_drivers.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace world_architect::import_export {
namespace {
constexpr int tileSize = 256;

bool valid(const GeoTiffMetadata &metadata) {
    const auto [columns, rows, bands] = metadata.dimensions;
    if (columns <= 0 || rows <= 0 || bands != 1 || !metadata.crsWkt ||
        metadata.crsWkt->trimmed().isEmpty() || !metadata.affine ||
        metadata.elevationUnit.source.trimmed().isEmpty() ||
        (metadata.noData && std::isinf(*metadata.noData))) {
        return false;
    }
    auto transform = metadata.affine->coefficients;
    double inverse[6];
    return std::ranges::all_of(transform,
                               [](double x) { return std::isfinite(x); }) &&
           GDALInvGeoTransform(transform.data(), inverse);
}

ExportResult writeBlocks(GDALRasterBandH band, const GeoTiffMetadata &metadata,
                         const ReadExportBlock &read) {
    const auto size = metadata.dimensions;
    std::vector<RasterSample> samples;
    std::vector<double> values;
    for (int y = 0; y < size.rows;) {
        const int height = std::min(tileSize, size.rows - y);
        for (int x = 0; x < size.columns;) {
            const int width = std::min(tileSize, size.columns - x);
            samples.assign(width * height, RasterSample{});
            if (!read({x, y, width, height}, samples)) {
                return ExportResult::sourceFailed;
            }
            values.clear();
            for (const auto &sample : samples) {
                if (sample.value) {
                    if (!std::isfinite(*sample.value) ||
                        sample.value == metadata.noData) {
                        return ExportResult::invalidSample;
                    }
                    values.push_back(*sample.value);
                } else if (metadata.noData) {
                    values.push_back(*metadata.noData);
                } else {
                    return ExportResult::invalidSample;
                }
            }
            if (GDALRasterIO(band, GF_Write, x, y, width, height, values.data(),
                             width, height, GDT_Float64, 0, 0) != CE_None) {
                return ExportResult::destinationFailed;
            }
            x += width;
        }
        y += height;
    }
    return ExportResult::success;
}
} // namespace

ExportResult exportGeoTiff(const QString &path, const GeoTiffMetadata &metadata,
                           const ReadExportBlock &read) {
    if (!read) {
        return ExportResult::sourceFailed;
    }
    if (!valid(metadata)) {
        return ExportResult::invalidMetadata;
    }
    const QFileInfo target(path);
    if (path.isEmpty() || target.exists() || target.isSymLink() ||
        QFileInfo::exists(path + ".aux.xml")) {
        return ExportResult::destinationFailed;
    }
    QTemporaryDir staging(target.absoluteDir().filePath(".wa-export-XXXXXX"));
    if (!staging.isValid()) {
        return ExportResult::destinationFailed;
    }
    const auto temp = staging.filePath("terrain.tif");
    detail::registerDrivers();
    const auto driver = GDALGetDriverByName("GTiff");
    if (!driver) {
        return ExportResult::destinationFailed;
    }
    const char *options[] = {"TILED=YES", "COMPRESS=DEFLATE",
                             "BIGTIFF=IF_SAFER", nullptr};
    std::unique_ptr<void, decltype(&GDALClose)> dataset(
        GDALCreate(driver, temp.toUtf8().constData(),
                   metadata.dimensions.columns, metadata.dimensions.rows, 1,
                   GDT_Float64, options),
        &GDALClose);
    if (!dataset) {
        return ExportResult::destinationFailed;
    }
    auto affine = metadata.affine->coefficients;
    const auto band = GDALGetRasterBand(dataset.get(), 1);
    if (!band ||
        GDALSetProjection(dataset.get(),
                          metadata.crsWkt->toUtf8().constData()) != CE_None ||
        GDALSetGeoTransform(dataset.get(), affine.data()) != CE_None ||
        GDALSetRasterUnitType(
            band, metadata.elevationUnit.source.toUtf8().constData()) !=
            CE_None ||
        (metadata.noData &&
         GDALSetRasterNoDataValue(band, *metadata.noData) != CE_None)) {
        return ExportResult::invalidMetadata;
    }
    const auto result = writeBlocks(band, metadata, read);
    if (result != ExportResult::success) {
        return result;
    }
    if (GDALClose(dataset.release()) != CE_None ||
        QFileInfo::exists(temp + ".aux.xml") || !QFile::rename(temp, path)) {
        return ExportResult::destinationFailed;
    }
    return ExportResult::success;
}
} // namespace world_architect::import_export
