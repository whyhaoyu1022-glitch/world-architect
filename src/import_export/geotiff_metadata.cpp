#include "geotiff_metadata.h"

#include <QFileInfo>

#include <cpl_vsi.h>
#include <gdal.h>
#include <ogr_srs_api.h>

#include <cmath>
#include <memory>
#include <mutex>

namespace world_architect::import_export {
namespace {

class ScopedGdalErrorHandler {
  public:
    ScopedGdalErrorHandler() { CPLPushErrorHandler(CPLQuietErrorHandler); }
    ~ScopedGdalErrorHandler() { CPLPopErrorHandler(); }
    ScopedGdalErrorHandler(const ScopedGdalErrorHandler &) = delete;
    ScopedGdalErrorHandler &operator=(const ScopedGdalErrorHandler &) = delete;
};

RasterElevationUnit readElevationUnit(GDALRasterBandH band) {
    const QString source = QString::fromUtf8(GDALGetRasterUnitType(band));
    const auto name = source.trimmed().toLower();
    if (name == QStringLiteral("m") || name == QStringLiteral("meter") ||
        name == QStringLiteral("meters") || name == QStringLiteral("metre") ||
        name == QStringLiteral("metres")) {
        return {source, 1.0};
    }
    if (name == QStringLiteral("international foot") ||
        name == QStringLiteral("ft_i")) {
        return {source, 0.3048};
    }
    if (name == QStringLiteral("us survey foot") ||
        name == QStringLiteral("ft_us") || name == QStringLiteral("us-ft")) {
        return {source, 1200.0 / 3937.0};
    }
    return {source, std::nullopt};
}

} // namespace

double RasterAffine::columnResolution() const {
    return std::hypot(coefficients[1], coefficients[4]);
}

double RasterAffine::rowResolution() const {
    return std::hypot(coefficients[2], coefficients[5]);
}

GeoTiffReadResult readGeoTiffMetadata(const QString &path) {
    const QFileInfo source(path);
    if (!source.isFile()) {
        return GeoTiffReadError::cannotRead;
    }

    static std::once_flag registered;
    std::call_once(registered, GDALAllRegister);
    const auto filename = source.absoluteFilePath().toUtf8();
    const ScopedGdalErrorHandler errorHandler;
    const char *const drivers[] = {"GTiff", nullptr};
    const auto handle =
        GDALOpenEx(filename.constData(), GDAL_OF_RASTER | GDAL_OF_READONLY,
                   drivers, nullptr, nullptr);
    const std::unique_ptr<void, decltype(&GDALClose)> dataset(handle,
                                                              &GDALClose);
    if (!dataset) {
        return GeoTiffReadError::cannotRead;
    }

    const RasterDimensions dimensions{GDALGetRasterXSize(dataset.get()),
                                      GDALGetRasterYSize(dataset.get()),
                                      GDALGetRasterCount(dataset.get())};
    if (dimensions.columns <= 0 || dimensions.rows <= 0 ||
        dimensions.bands <= 0) {
        return GeoTiffReadError::cannotRead;
    }
    const auto elevationBand = GDALGetRasterBand(dataset.get(), 1);
    if (!elevationBand) {
        return GeoTiffReadError::cannotRead;
    }
    GeoTiffMetadata metadata{.dimensions = dimensions,
                             .crsWkt = {},
                             .affine = {},
                             .elevationUnit = readElevationUnit(elevationBand)};
    if (const auto reference = GDALGetSpatialRef(dataset.get())) {
        const char *const options[] = {"FORMAT=WKT2_2019", nullptr};
        char *wkt = nullptr;
        const auto result = OSRExportToWktEx(reference, &wkt, options);
        const std::unique_ptr<char, decltype(&VSIFree)> serialized(wkt,
                                                                   &VSIFree);
        if (result != OGRERR_NONE || !serialized || *serialized.get() == '\0') {
            return GeoTiffReadError::invalidSpatialReference;
        }
        metadata.crsWkt = QString::fromUtf8(serialized.get());
    }
    RasterAffine affine{};
    if (GDALGetGeoTransform(dataset.get(), affine.coefficients.data()) ==
        CE_None) {
        metadata.affine = affine;
    }
    return metadata;
}

} // namespace world_architect::import_export
