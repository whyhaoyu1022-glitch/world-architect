#include "proj_runtime.h"

#include <QCoreApplication>
#include <QTemporaryDir>

#include <iostream>

int main(int argc, char *argv[]) {
    const QCoreApplication application(argc, argv);
    const QTemporaryDir emptyResources;
    if (!emptyResources.isValid() ||
        world_architect::geo::checkOfflineProj(
            emptyResources.path().toStdWString()) !=
            world_architect::geo::ProjRuntimeError::databaseUnavailable) {
        std::cerr << "Missing bundled PROJ database was not rejected\n";
        return 1;
    }

    const auto directory =
        QCoreApplication::applicationDirPath().toStdWString();
    if (const auto error = world_architect::geo::checkOfflineProj(directory)) {
        std::cerr << "Bundled PROJ check failed with error "
                  << static_cast<int>(*error) << '\n';
        return 1;
    }
    std::cout << "Bundled offline PROJ database resolved EPSG:4326\n";
    return 0;
}
