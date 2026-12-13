#pragma once

#include <QString>

namespace world_architect::application {

struct DemImportRequest {
    QString sourcePath;
    QString crsWkt;
    QString elevationUnit;
    double metersPerUnit;
};

} // namespace world_architect::application
