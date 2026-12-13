#include "geotiff_metadata.h"

#include <QCoreApplication>

#include <iostream>

int main(int argc, char **argv) {
    const QCoreApplication application(argc, argv);
    using namespace world_architect::import_export;
    if (application.arguments().size() != 2) {
        std::cerr << "Expected one GeoTIFF fixture path\n";
        return 1;
    }
    configureGeoTiffRuntime(application.applicationDirPath());
    const auto fixture = application.arguments().at(1);
    const auto result = readGeoTiffMetadata(fixture);
    const auto *metadata = std::get_if<GeoTiffMetadata>(&result);
    const RasterDimensions expected{4, 3, 1};
    if (!metadata || metadata->dimensions != expected || !metadata->crsWkt ||
        !metadata->crsWkt->contains(QStringLiteral("ID[\"EPSG\",4326]")) ||
        metadata->elevationUnit.source != QStringLiteral("m") ||
        metadata->noData != -9999.0) {
        std::cerr << "Staged GeoTIFF runtime returned incorrect metadata\n";
        return 1;
    }
    const auto zero = readGeoTiffSample(fixture, 2, 0);
    const auto missing = readGeoTiffSample(fixture, 3, 0);
    const auto *zeroSample = std::get_if<RasterSample>(&zero);
    const auto *missingSample = std::get_if<RasterSample>(&missing);
    if (!zeroSample || zeroSample->value != 0.0 || !missingSample ||
        missingSample->value.has_value()) {
        std::cerr << "Staged GeoTIFF runtime returned incorrect pixels\n";
        return 1;
    }
    std::cout << "Isolated Release GeoTIFF read: 4x3x1, EPSG:4326, m, "
                 "valid zero and NoData -9999\n";
}
