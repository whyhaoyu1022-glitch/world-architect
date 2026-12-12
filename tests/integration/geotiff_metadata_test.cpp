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
    const auto result = readGeoTiffMetadata(path);
    REQUIRE(std::holds_alternative<GeoTiffMetadata>(result));
    const RasterDimensions expected{4, 3, 1};
    CHECK(std::get<GeoTiffMetadata>(result).dimensions == expected);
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
    const auto result = readGeoTiffMetadata(truncated.fileName());
    REQUIRE(std::holds_alternative<GeoTiffReadError>(result));
    CHECK(std::get<GeoTiffReadError>(result) == GeoTiffReadError::cannotRead);
}

TEST_CASE("GeoTIFF reports its CRS and leaves a missing CRS unknown",
          "[geotiff-crs]") {
    const auto referenced =
        readGeoTiffMetadata(QStringLiteral("dem-reference.tif"));
    REQUIRE(std::holds_alternative<GeoTiffMetadata>(referenced));
    const auto &reference =
        std::get<GeoTiffMetadata>(referenced).horizontalCrsWkt;
    REQUIRE(reference);
    CHECK(reference->startsWith(QStringLiteral("GEOGCRS[")));
    CHECK(reference->contains(QStringLiteral("ID[\"EPSG\",4326]")));

    const auto unreferenced =
        readGeoTiffMetadata(QStringLiteral("dem-no-reference.tif"));
    REQUIRE(std::holds_alternative<GeoTiffMetadata>(unreferenced));
    CHECK_FALSE(std::get<GeoTiffMetadata>(unreferenced).horizontalCrsWkt);
}
