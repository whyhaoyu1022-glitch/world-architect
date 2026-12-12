#include "application.h"

#include "dem_import_menu.h"
#include "error_dialog.h"
#include "geotiff_metadata.h"
#include "main_window.h"
#include "project_menu.h"
#include "project_session.h"

#include <QApplication>
#include <QTimer>

#include <utility>

namespace world_architect::app {
namespace {

QString errorMessage(logging::LogFileError error) {
    using logging::LogFileError;
    switch (error) {
    case LogFileError::locateDirectory:
        return QStringLiteral("无法确定应用日志目录。");
    case LogFileError::createDirectory:
        return QStringLiteral("无法创建应用日志目录。");
    case LogFileError::openFile:
        return QStringLiteral("无法打开应用日志文件。");
    }
    return QStringLiteral("应用日志初始化失败。");
}

} // namespace

void reportRecoverableError(logging::ApplicationLog &log, QWidget &parent,
                            logging::LogFileError error) {
    log.recordError(error);
    ui::showErrorDialog(parent, errorMessage(error) +
                                    QStringLiteral("你可以继续使用应用。"));
}

int runApplication(const std::filesystem::path &logDirectory,
                   logging::DebugOutput debugOutput) {
    logging::ApplicationLog log(logDirectory, std::move(debugOutput));
    log.applicationStarted();

    application::ProjectSession projects;
    ui::MainWindow window;
    installProjectMenu(window, projects);
    import_export::configureGeoTiffRuntime(
        QCoreApplication::applicationDirPath());
    installDemImportMenu(window, projects);
    window.show();
    if (const auto error = log.fileError()) {
        QTimer::singleShot(0, &window, [&log, &window, error = *error] {
            reportRecoverableError(log, window, error);
        });
    }

    const int exitCode = QApplication::exec();
    if (exitCode == 0) {
        log.applicationStopped();
    }
    return exitCode;
}

} // namespace world_architect::app
