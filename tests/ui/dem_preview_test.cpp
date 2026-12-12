#include "dem_import_menu.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
#include <QMainWindow>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTest>
#include <QTimer>

using namespace world_architect;

class DemPreviewTest final : public QObject {
    Q_OBJECT

  private slots:
    void showsMetadataAndCancelsWithoutChanges() {
        QMainWindow window;
        window.show();
        app::installDemImportMenu(window);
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
        const bool confirmed = app::showDemImportPreview(window, path);
        responder.stop();
        QVERIFY(inspected);
        QVERIFY(!confirmed);
        QCOMPARE(layers->widget(), existingLayers);
        QCOMPARE(existingLayers->text(), QStringLiteral("已有图层"));
        QVERIFY(source.open(QIODevice::ReadOnly));
        QCOMPARE(source.readAll(), before);
    }

    void asksForMissingCrsAndElevationUnit() {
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
            auto *buttons = dialog->findChild<QDialogButtonBox *>();
            if (crs && unit && buttons) {
                auto *confirm = buttons->button(QDialogButtonBox::Ok);
                const bool initiallyBlocked =
                    !confirm->isEnabled() && crs->toPlainText().isEmpty() &&
                    crs->placeholderText().contains(QStringLiteral("请指定")) &&
                    unit->currentIndex() == 0;
                unit->setCurrentIndex(1);
                const bool stillBlocked = !confirm->isEnabled();
                crs->setPlainText(
                    QStringLiteral("GEOGCRS[\"已明确来源的 CRS\"]"));
                inspected =
                    initiallyBlocked && stillBlocked && confirm->isEnabled();
            }
            dialog->reject();
        });
        responder.start(10);
        const bool confirmed = app::showDemImportPreview(
            window, QStringLiteral("dem-no-reference.tif"));
        responder.stop();
        QVERIFY(inspected);
        QVERIFY(!confirmed);
    }
};

QTEST_MAIN(DemPreviewTest)

#include "dem_preview_test.moc"
