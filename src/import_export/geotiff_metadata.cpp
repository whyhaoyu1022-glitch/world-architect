#include "geotiff_metadata.h"

#include <QDir>
#include <QFileInfo>

#include <cpl_conv.h>
#include <cpl_vsi.h>
#include <gdal.h>
#include <ogr_srs_api.h>

#include <algorithm>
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

std::optional<QString> exportCrs(OGRSpatialReferenceH reference) {
    const char *const options[] = {"FORMAT=WKT2_2019", nullptr};
    char *wkt = nullptr;
    const auto result = OSRExportToWktEx(reference, &wkt, options);
    const std::unique_ptr<char, decltype(&VSIFree)> serialized(wkt, &VSIFree);
    if (result != OGRERR_NONE || !serialized || *serialized.get() == '\0') {
        return std::nullopt;
    }
    return QString::fromUtf8(serialized.get());
}

using Dataset = std::unique_ptr<void, decltype(&GDALClose)>;

Dataset openGeoTiff(const QString &path) {
    const QFileInfo source(path);
    if (!source.isFile()) {
        return Dataset(nullptr, &GDALClose);
    }

    static std::once_flag registered;
    std::call_once(registered, GDALAllRegister);
    const auto filename = source.absoluteFilePath().toUtf8();
    const char *const drivers[] = {"GTiff", nullptr};
    return Dataset(GDALOpenEx(filename.constData(),
                              GDAL_OF_RASTER | GDAL_OF_READONLY, drivers,
                              nullptr, nullptr),
                   &GDALClose);
}

std::optional<double> readNoData(GDALRasterBandH band) {
    int isDefined = 0;
    const auto value = GDALGetRasterNoDataValue(band, &isDefined);
    return isDefined ? std::optional<double>(value) : std::nullopt;
}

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

void configureGeoTiffRuntime(const QString &resourcesRoot) {
    const QDir root(resourcesRoot);
    const auto proj = root.filePath(QStringLiteral("share/proj"));
    if (QFileInfo(QDir(proj).filePath(QStringLiteral("proj.db"))).isFile()) {
        const auto path = proj.toUtf8();
        const char *const directories[] = {path.constData(), nullptr};
        OSRSetPROJSearchPaths(directories);
    }
    const auto gdal = root.filePath(QStringLiteral("share/gdal"));
    if (QFileInfo(gdal).isDir()) {
        CPLSetConfigOption("GDAL_DATA", gdal.toUtf8().constData());
    }
    OSRSetPROJEnableNetwork(false);
}

std::optional<QString> parseDemCrs(const QString &wkt) {
    const ScopedGdalErrorHandler errorHandler;
    const std::unique_ptr<void, decltype(&OSRDestroySpatialReference)>
        reference(OSRNewSpatialReference(nullptr), &OSRDestroySpatialReference);
    auto text = wkt.trimmed().toUtf8();
    auto *cursor = text.data();
    if (!reference || text.isEmpty() || text.contains('\0') ||
        OSRImportFromWkt(reference.get(), &cursor) != OGRERR_NONE ||
        *cursor != '\0' || OSRValidate(reference.get()) != OGRERR_NONE ||
        !(OSRIsGeographic(reference.get()) ||
          OSRIsProjected(reference.get()))) {
        return std::nullopt;
    }
    return exportCrs(reference.get());
}

double RasterAffine::columnResolution() const {
    return std::hypot(coefficients[1], coefficients[4]);
}

double RasterAffine::rowResolution() const {
    return std::hypot(coefficients[2], coefficients[5]);
}

GeoTiffReadResult readGeoTiffMetadata(const QString &path) {
    const ScopedGdalErrorHandler errorHandler;
    const auto dataset = openGeoTiff(path);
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
                             .elevationUnit = readElevationUnit(elevationBand),
                             .noData = readNoData(elevationBand)};
    if (const auto reference = GDALGetSpatialRef(dataset.get())) {
        metadata.crsWkt = exportCrs(reference);
        if (!metadata.crsWkt) {
            return GeoTiffReadError::invalidSpatialReference;
        }
    }
    RasterAffine affine{};
    if (GDALGetGeoTransform(dataset.get(), affine.coefficients.data()) ==
        CE_None) {
        metadata.affine = affine;
    }
    return metadata;
}

GeoTiffSampleResult readGeoTiffSample(const QString &path, int column,
                                      int row) {
    const ScopedGdalErrorHandler errorHandler;
    const auto dataset = openGeoTiff(path);
    if (!dataset) {
        return GeoTiffReadError::cannotRead;
    }
    if (column < 0 || row < 0 || column >= GDALGetRasterXSize(dataset.get()) ||
        row >= GDALGetRasterYSize(dataset.get())) {
        return GeoTiffReadError::outsideRaster;
    }
    const auto band = GDALGetRasterBand(dataset.get(), 1);
    if (!band) {
        return GeoTiffReadError::cannotRead;
    }

    double value = 0.0;
    if (GDALRasterIO(band, GF_Read, column, row, 1, 1, &value, 1, 1,
                     GDT_Float64, 0, 0) != CE_None) {
        return GeoTiffReadError::cannotRead;
    }
    const auto noData = readNoData(band);
    const bool missing = noData && (value == *noData ||
                                    (std::isnan(value) && std::isnan(*noData)));
    return RasterSample{missing ? std::nullopt : std::optional<double>(value)};
}

GeoTiffTileResult readGeoTiffTile(const QString &path, int tileColumn,
                                  int tileRow) {
    const ScopedGdalErrorHandler errorHandler;
    const auto dataset = openGeoTiff(path);
    if (!dataset) {
        return GeoTiffReadError::cannotRead;
    }
    const auto band = GDALGetRasterBand(dataset.get(), 1);
    if (!band) {
        return GeoTiffReadError::cannotRead;
    }
    int tileWidth = 0;
    int tileHeight = 0;
    GDALGetBlockSize(band, &tileWidth, &tileHeight);
    const int width = GDALGetRasterXSize(dataset.get());
    const int height = GDALGetRasterYSize(dataset.get());
    if (tileWidth <= 0 || tileHeight <= 0 || width <= 0 || height <= 0) {
        return GeoTiffReadError::cannotRead;
    }
    if (tileColumn < 0 || tileRow < 0 || tileColumn > (width - 1) / tileWidth ||
        tileRow > (height - 1) / tileHeight) {
        return GeoTiffReadError::outsideRaster;
    }

    const int x = tileColumn * tileWidth;
    const int y = tileRow * tileHeight;
    const int columns = std::min<int>(tileWidth, width - x);
    const int rows = std::min<int>(tileHeight, height - y);
    RasterTile result{x, y, columns, rows, {}};
    const auto sampleCount = static_cast<std::size_t>(columns) * rows;
    if (sampleCount > result.values.max_size()) {
        return GeoTiffReadError::cannotRead;
    }
    try {
        result.values.resize(sampleCount);
    } catch (const std::bad_alloc &) {
        return GeoTiffReadError::cannotRead;
    }
    if (GDALRasterIO(band, GF_Read, x, y, columns, rows, result.values.data(),
                     columns, rows, GDT_Float64, 0, 0) != CE_None) {
        return GeoTiffReadError::cannotRead;
    }
    return result;
}

} // namespace world_architect::import_export
