#include "geotiff_metadata.h"

#include <QFile>
#include <QTemporaryDir>

#include <catch2/catch_test_macros.hpp>

using namespace world_architect::import_export;

TEST_CASE("GeoTIFF dimensions match the independent DEM reference",
          "[geotiff-dimensions]") {
    const QTemporaryDir temporary;
    REQUIRE(temporary.isValid());
    const auto path = temporary.filePath(QStringLiteral("地形参考.tif"));
    REQUIRE(QFile::copy(QStringLiteral("dem-reference.tif"), path));
    const auto result = readGeoTiffDimensions(path);
    REQUIRE(std::holds_alternative<RasterDimensions>(result));
    const RasterDimensions expected{4, 3, 1};
    CHECK(std::get<RasterDimensions>(result) == expected);
}

TEST_CASE("A truncated GeoTIFF returns a read error", "[geotiff-dimensions]") {
    const QTemporaryDir temporary;
    REQUIRE(temporary.isValid());
    QFile original(QStringLiteral("dem-reference.tif"));
    REQUIRE(original.open(QIODevice::ReadOnly));
    const auto header = original.read(6);
    REQUIRE(header.size() == 6);

    QFile truncated(temporary.filePath(QStringLiteral("incomplete.tif")));
    REQUIRE(truncated.open(QIODevice::WriteOnly));
    REQUIRE(truncated.write(header) == header.size());
    truncated.close();
    const auto result = readGeoTiffDimensions(truncated.fileName());
    REQUIRE(std::holds_alternative<GeoTiffReadError>(result));
    CHECK(std::get<GeoTiffReadError>(result) == GeoTiffReadError::cannotRead);
}
