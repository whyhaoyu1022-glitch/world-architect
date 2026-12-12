#include "dem_import_menu.h"
#include "project_session.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDirIterator>
#include <QDockWidget>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QMainWindow>
#include <QMap>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

using namespace world_architect;

namespace {

QMap<QString, QByteArray> projectSnapshot(const QString &project) {
    const QDir root(project);
    QMap<QString, QByteArray> snapshot;
    QDirIterator entries(project,
                         QDir::AllEntries | QDir::NoDotAndDotDot |
                             QDir::Hidden | QDir::System,
                         QDirIterator::Subdirectories);
    while (entries.hasNext()) {
        const auto path = entries.next();
        const auto name = root.relativeFilePath(path);
        if (entries.fileInfo().isDir()) {
            snapshot.insert(name + QLatin1Char('/'), {});
        } else {
            QFile file(path);
            snapshot.insert(name, file.open(QIODevice::ReadOnly)
                                      ? file.readAll()
                                      : QByteArray{});
        }
    }
    return snapshot;
}

} // namespace

class DemPreviewTest final : public QObject {
    Q_OBJECT

  private slots:
    void showsMetadataAndCancelsWithoutChanges() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        application::ProjectSession projects;
        QVERIFY(!projects.create(directory.path(), QStringLiteral("原项目")));
        const auto project = projects.current()->directory;
        const auto projectBefore = projectSnapshot(project);
        QVERIFY(projectBefore.contains(QStringLiteral("project.json")));
        QMainWindow window;
        window.show();
        app::installDemImportMenu(window, projects);
        QVERIFY(window.findChild<QAction *>(
            QStringLiteral("previewDemImportAction")));
        auto *layers = new QDockWidget(QStringLiteral("图层"), &window);
        auto *existingLayers = new QLabel(QStringLiteral("已有图层"), layers);
        layers->setWidget(existingLayers);
        window.addDockWidget(Qt::LeftDockWidgetArea, layers);

        const auto path = QStringLiteral("dem-reference.tif");
        QFile source(path);
        QVERIFY(source.open(QIODevice::ReadOnly));
        const QByteArray before = source.readAll();
        source.close();
        bool inspected = false;
        QTimer responder;
        connect(&responder, &QTimer::timeout, [&] {
            auto *dialog =
                qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!dialog) {
                return;
            }
            auto *dimensions = dialog->findChild<QLabel *>(
                QStringLiteral("demPreviewDimensions"));
            auto *crs = dialog->findChild<QPlainTextEdit *>(
                QStringLiteral("demPreviewCrs"));
            auto *unit = dialog->findChild<QLabel *>(
                QStringLiteral("demPreviewOriginalUnit"));
            auto *noData =
                dialog->findChild<QLabel *>(QStringLiteral("demPreviewNoData"));
            auto *buttons = dialog->findChild<QDialogButtonBox *>();
            inspected =
                dialog->objectName() == QStringLiteral("demPreviewDialog") &&
                dimensions &&
                dimensions->text().contains(
                    QStringLiteral("4 列 × 3 行，1 个波段")) &&
                crs &&
                crs->toPlainText().contains(QStringLiteral("EPSG\",4326")) &&
                unit && unit->text() == QStringLiteral("m") && noData &&
                noData->text() == QStringLiteral("-9999") && buttons &&
                buttons->button(QDialogButtonBox::Ok)->isEnabled();
            if (buttons) {
                buttons->button(QDialogButtonBox::Cancel)->click();
            } else {
                dialog->reject();
            }
        });
        responder.start(10);
        const bool confirmed =
            app::previewDemImportForProject(window, projects, path);
        responder.stop();
        QVERIFY(inspected);
        QVERIFY(!confirmed);
        QVERIFY(!projects.pendingDemImport().has_value());
        QCOMPARE(projectSnapshot(project), projectBefore);
        QCOMPARE(layers->widget(), existingLayers);
        QCOMPARE(existingLayers->text(), QStringLiteral("已有图层"));
        QVERIFY(source.open(QIODevice::ReadOnly));
        QCOMPARE(source.readAll(), before);
    }

    void validatesMissingCrsAndPassesConfirmedParametersToProject() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        application::ProjectSession projects;
        QVERIFY(!projects.create(directory.path(), QStringLiteral("新项目")));
        const auto project = projects.current()->directory;
        const auto projectBefore = projectSnapshot(project);
        const auto path = QStringLiteral("dem-no-reference.tif");
        QMainWindow window;
        window.show();
        bool inspected = false;
        QTimer responder;
        connect(&responder, &QTimer::timeout, [&] {
            auto *dialog =
                qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!dialog) {
                return;
            }
            auto *crs = dialog->findChild<QPlainTextEdit *>(
                QStringLiteral("demPreviewCrs"));
            auto *unit = dialog->findChild<QComboBox *>(
                QStringLiteral("demPreviewUnitChoice"));
            auto *error = dialog->findChild<QLabel *>(
                QStringLiteral("demPreviewCrsError"));
            auto *buttons = dialog->findChild<QDialogButtonBox *>();
            if (!crs || !unit || !error || !buttons) {
                dialog->reject();
                return;
            }
            auto *confirm = buttons->button(QDialogButtonBox::Ok);
            const bool initiallyBlocked = !confirm->isEnabled() &&
                                          crs->toPlainText().isEmpty() &&
                                          unit->currentIndex() == 0;
            unit->setCurrentIndex(3);
            const bool stillBlocked = !confirm->isEnabled();
            crs->setPlainText(QStringLiteral("无效坐标参考"));
            confirm->click();
            const bool rejectedMalformed =
                dialog->isVisible() && error->isVisible() &&
                !projects.pendingDemImport().has_value();
            crs->setPlainText(QStringLiteral(
                "GEOGCS[\"Manual WGS84\",DATUM[\"WGS_1984\",SPHEROID[\"WGS "
                "84\","
                "6378137,298.257223563]],PRIMEM[\"Greenwich\",0],"
                "UNIT[\"degree\",0.0174532925199433]]"));
            inspected = initiallyBlocked && stillBlocked && rejectedMalformed;
            confirm->click();
            if (dialog->isVisible()) {
                dialog->reject();
            }
        });
        responder.start(10);
        const bool confirmed =
            app::previewDemImportForProject(window, projects, path);
        responder.stop();
        QVERIFY(inspected);
        QVERIFY(confirmed);
        QVERIFY(projects.pendingDemImport().has_value());
        const auto &request = *projects.pendingDemImport();
        QCOMPARE(request.sourcePath, QFileInfo(path).absoluteFilePath());
        QVERIFY(request.crsWkt.startsWith(QStringLiteral("GEOGCRS[")));
        QVERIFY(request.crsWkt.contains(QStringLiteral("Manual WGS84")));
        QCOMPARE(request.elevationUnit, QStringLiteral("ft_us"));
        QCOMPARE(request.metersPerUnit, 1200.0 / 3937.0);
        QCOMPARE(projectSnapshot(project), projectBefore);
    }
};

QTEST_MAIN(DemPreviewTest)

#include "dem_preview_test.moc"
