#include "geotiff_export.h"

#include <QFileInfo>
#include <QTemporaryDir>

#include <catch2/catch_test_macros.hpp>
#include <gdal.h>
#include <ogr_srs_api.h>

#include <memory>
#include <vector>

using namespace world_architect::import_export;

namespace {
GeoTiffMetadata terrain() {
    return {{257, 2, 1},
            QStringLiteral(
                "GEOGCS[\"WGS 84\",DATUM[\"WGS_1984\",SPHEROID[\"WGS "
                "84\",6378137,298.257223563]],PRIMEM[\"Greenwich\",0],UNIT["
                "\"degree\",0.0174532925199433],AUTHORITY[\"EPSG\",\"4326\"]]"),
            RasterAffine{{10, 0.25, 0, 40, 0, -0.25}},
            {QStringLiteral("m"), 1.0},
            -9999};
}
} // namespace

TEST_CASE("Independent GDAL read checks a compressed elevation export across a "
          "tile boundary",
          "[geotiff-export]") {
    QTemporaryDir folder;
    REQUIRE(folder.isValid());
    const auto path = folder.filePath(QStringLiteral("地形.tif"));
    int calls = 0;
    const ReadExportBlock source = [&](ExportBlock b,
                                       std::span<RasterSample> samples) {
        ++calls;
        for (int row = 0; row < b.height; ++row) {
            for (int col = 0; col < b.width; ++col) {
                const int x = col + b.column;
                if (x != 1) {
                    samples[row * b.width + col].value =
                        x - 500.5 * (row + b.row);
                }
            }
        }
        return true;
    };
    REQUIRE(exportGeoTiff(path, terrain(), source) == ExportResult::success);
    REQUIRE(calls == 2);
    CHECK(exportGeoTiff(path, terrain(), source) ==
          ExportResult::destinationFailed);
    std::unique_ptr<void, decltype(&GDALClose)> ds(
        GDALOpen(path.toUtf8().constData(), GA_ReadOnly), &GDALClose);
    REQUIRE(ds);
    CHECK(GDALGetRasterXSize(ds.get()) == 257);
    CHECK(GDALGetRasterYSize(ds.get()) == 2);
    CHECK(GDALGetRasterCount(ds.get()) == 1);
    const auto crs = GDALGetSpatialRef(ds.get());
    REQUIRE(crs);
    CHECK(QString::fromUtf8(OSRGetAuthorityCode(crs, nullptr)) == "4326");
    std::array<double, 6> transform{};
    REQUIRE(GDALGetGeoTransform(ds.get(), transform.data()) == CE_None);
    const std::array<double, 6> expected{10, 0.25, 0, 40, 0, -0.25};
    CHECK(transform == expected);
    CHECK(QString::fromUtf8(GDALGetMetadataItem(
              ds.get(), "COMPRESSION", "IMAGE_STRUCTURE")) == "DEFLATE");
    const auto band = GDALGetRasterBand(ds.get(), 1);
    REQUIRE(band);
    CHECK(QString::fromUtf8(GDALGetRasterUnitType(band)) == "m");
    int defined = 0;
    CHECK(GDALGetRasterNoDataValue(band, &defined) == -9999);
    REQUIRE(defined);
    std::vector<double> pixels(514);
    REQUIRE(GDALRasterIO(band, GF_Read, 0, 0, 257, 2, pixels.data(), 257, 2,
                         GDT_Float64, 0, 0) == CE_None);
    for (int x = 0; x < 257; ++x) {
        CHECK(pixels[x] == (x == 1 ? -9999 : x));
        CHECK(pixels[257 + x] == (x == 1 ? -9999 : x - 500.5));
    }
}

TEST_CASE("Interrupted reads and ambiguous elevations publish no output",
          "[geotiff-export]") {
    QTemporaryDir folder;
    REQUIRE(folder.isValid());
    const auto path = folder.filePath("missing.tif");
    auto metadata = terrain();
    const ReadExportBlock interrupted =
        [](ExportBlock b, std::span<RasterSample>) { return b.column == 0; };
    CHECK(exportGeoTiff(path, metadata, interrupted) ==
          ExportResult::sourceFailed);
    CHECK_FALSE(QFileInfo::exists(path));
    CHECK(exportGeoTiff(path, metadata,
                        [](ExportBlock, std::span<RasterSample> samples) {
                            samples.front().value = -9999;
                            return true;
                        }) == ExportResult::invalidSample);
    metadata.crsWkt.reset();
    CHECK(exportGeoTiff(path, metadata, interrupted) ==
          ExportResult::invalidMetadata);
    CHECK_FALSE(QFileInfo::exists(path));
}
