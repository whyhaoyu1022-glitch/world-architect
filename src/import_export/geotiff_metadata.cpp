#include "geotiff_metadata.h"

#include <QFileInfo>

#include <gdal.h>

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

GeoTiffDimensions readGeoTiffDimensions(const QString &path) {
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
    return dimensions;
}

} // namespace world_architect::import_export
