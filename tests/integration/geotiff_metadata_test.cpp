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
    const auto &reference = std::get<GeoTiffMetadata>(referenced).crsWkt;
    REQUIRE(reference);
    CHECK(reference->startsWith(QStringLiteral("GEOGCRS[")));
    CHECK(reference->contains(QStringLiteral("ID[\"EPSG\",4326]")));

    const auto unreferenced =
        readGeoTiffMetadata(QStringLiteral("dem-no-reference.tif"));
    REQUIRE(std::holds_alternative<GeoTiffMetadata>(unreferenced));
    CHECK_FALSE(std::get<GeoTiffMetadata>(unreferenced).crsWkt);
}

TEST_CASE("Non-square GeoTIFF pixels retain separate scales and row direction",
          "[geotiff-affine]") {
    const auto result =
        readGeoTiffMetadata(QStringLiteral("dem-reference.tif"));
    REQUIRE(std::holds_alternative<GeoTiffMetadata>(result));
    const auto &affine = std::get<GeoTiffMetadata>(result).affine;
    REQUIRE(affine);
    const std::array<double, 6> expected{12.0, 0.25, 0.0, 55.0, 0.0, -0.5};
    CHECK(affine->coefficients == expected);
    CHECK(affine->columnResolution() == 0.25);
    CHECK(affine->rowResolution() == 0.5);
    CHECK(affine->coefficients[5] < 0.0);
}

TEST_CASE("GeoTIFF preserves the original elevation unit or requests one",
          "[geotiff-unit]") {
    const auto referenced =
        readGeoTiffMetadata(QStringLiteral("dem-reference.tif"));
    REQUIRE(std::holds_alternative<GeoTiffMetadata>(referenced));
    const auto &defined = std::get<GeoTiffMetadata>(referenced).elevationUnit;
    CHECK(defined.source == QStringLiteral("m"));
    REQUIRE(defined.metersPerUnit);
    CHECK(*defined.metersPerUnit == 1.0);

    const auto unreferenced =
        readGeoTiffMetadata(QStringLiteral("dem-no-reference.tif"));
    REQUIRE(std::holds_alternative<GeoTiffMetadata>(unreferenced));
    const auto &unknown = std::get<GeoTiffMetadata>(unreferenced).elevationUnit;
    CHECK(unknown.source.isEmpty());
    CHECK_FALSE(unknown.metersPerUnit);
}

TEST_CASE("GeoTIFF distinguishes valid zero and NoData in the same row",
          "[geotiff-nodata]") {
    const auto path = QStringLiteral("dem-reference.tif");
    const auto metadata = readGeoTiffMetadata(path);
    REQUIRE(std::holds_alternative<GeoTiffMetadata>(metadata));
    const auto noData = std::get<GeoTiffMetadata>(metadata).noData;
    REQUIRE(noData);
    CHECK(*noData == -9999.0);

    const auto zero = readGeoTiffSample(path, 2, 0);
    REQUIRE(std::holds_alternative<RasterSample>(zero));
    REQUIRE(std::get<RasterSample>(zero).value);
    CHECK(*std::get<RasterSample>(zero).value == 0.0);

    const auto missing = readGeoTiffSample(path, 3, 0);
    REQUIRE(std::holds_alternative<RasterSample>(missing));
    CHECK_FALSE(std::get<RasterSample>(missing).value);

    const auto outside = readGeoTiffSample(path, 4, 0);
    REQUIRE(std::holds_alternative<GeoTiffReadError>(outside));
    CHECK(std::get<GeoTiffReadError>(outside) ==
          GeoTiffReadError::outsideRaster);
}

TEST_CASE("Reading a GeoTIFF edge tile returns only valid pixels",
          "[geotiff-edge-tile]") {
    const auto path = QStringLiteral("dem-tiled-edge.tif");
    const auto edge = readGeoTiffTile(path, 1, 1);
    REQUIRE(std::holds_alternative<RasterTile>(edge));
    const auto &partial = std::get<RasterTile>(edge);
    CHECK(partial.columnOffset == 16);
    CHECK(partial.rowOffset == 16);
    CHECK(partial.columns == 3);
    CHECK(partial.rows == 2);
    const std::vector<double> expected{1616.0, 1617.0, 1618.0,
                                       1716.0, 1717.0, 1718.0};
    CHECK(partial.values == expected);

    const auto first = readGeoTiffTile(path, 0, 0);
    REQUIRE(std::holds_alternative<RasterTile>(first));
    CHECK(std::get<RasterTile>(first).values.size() == 256);
    const auto outside = readGeoTiffTile(path, 2, 1);
    REQUIRE(std::holds_alternative<GeoTiffReadError>(outside));
    CHECK(std::get<GeoTiffReadError>(outside) ==
          GeoTiffReadError::outsideRaster);
}
