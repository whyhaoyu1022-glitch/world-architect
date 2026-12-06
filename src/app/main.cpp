#include "application.h"

#include <QApplication>
#include <QStandardPaths>

int main(int argc, char *argv[]) {
    QApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("WorldArchitect"));
    const auto localData =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    const auto logDirectory =
        localData.isEmpty()
            ? std::filesystem::path{}
            : std::filesystem::path(localData.toStdWString()) / L"logs";
    return world_architect::app::runApplication(logDirectory);
}
