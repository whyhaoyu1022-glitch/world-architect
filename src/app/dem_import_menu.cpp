#include "dem_import_menu.h"

#include "dem_preview_dialog.h"
#include "error_dialog.h"
#include "geotiff_metadata.h"
#include "project_session.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>

namespace world_architect::app {

bool previewDemImportForProject(QWidget &parent,
                                application::ProjectSession &projects,
                                const QString &path) {
    if (!projects.current()) {
        ui::showErrorDialog(parent, QStringLiteral("请先新建或打开项目。"));
        return false;
    }
    const auto result = import_export::readGeoTiffMetadata(path);
    const auto *metadata = std::get_if<import_export::GeoTiffMetadata>(&result);
    if (!metadata) {
        ui::showErrorDialog(
            parent, QStringLiteral("无法读取 GeoTIFF 元数据，请检查文件。"));
        return false;
    }
    const auto confirmed =
        ui::confirmDemPreview(parent,
                              {
                                  metadata->dimensions.columns,
                                  metadata->dimensions.rows,
                                  metadata->dimensions.bands,
                                  metadata->crsWkt,
                                  metadata->elevationUnit.source,
                                  metadata->elevationUnit.metersPerUnit,
                                  metadata->noData,
                              },
                              import_export::parseDemCrs);
    if (!confirmed) {
        return false;
    }
    return projects.stageDemImport({QFileInfo(path).absoluteFilePath(),
                                    confirmed->crsWkt, confirmed->elevationUnit,
                                    confirmed->metersPerUnit});
}

void installDemImportMenu(QMainWindow &window,
                          application::ProjectSession &projects) {
    const auto title = QStringLiteral("文件");
    auto *bar = window.menuBar();
    QMenu *file = nullptr;
    for (auto *action : bar->actions()) {
        if (action->text() == title && action->menu()) {
            file = action->menu();
            break;
        }
    }
    if (!file) {
        file = bar->addMenu(title);
    }
    auto *preview = file->addAction(QStringLiteral("预览 DEM 导入…"));
    preview->setObjectName(QStringLiteral("previewDemImportAction"));
    QObject::connect(
        preview, &QAction::triggered, &window, [&window, &projects] {
            const auto path = QFileDialog::getOpenFileName(
                &window, QStringLiteral("选择 GeoTIFF 高程文件"), {},
                QStringLiteral("GeoTIFF (*.tif *.tiff)"));
            if (!path.isEmpty() &&
                previewDemImportForProject(window, projects, path)) {
                window.statusBar()->showMessage(
                    QStringLiteral("已确认 DEM 参数"), 3000);
            }
        });
}

} // namespace world_architect::app
