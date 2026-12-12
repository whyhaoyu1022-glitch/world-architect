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
    GeoTiffMetadata metadata{
        .dimensions = dimensions, .crsWkt = {}, .affine = {}};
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
