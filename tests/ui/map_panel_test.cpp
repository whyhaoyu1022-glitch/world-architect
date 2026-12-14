#include "main_window.h"
#include "map_canvas.h"
#include "task_panel.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDockWidget>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QTest>

#include <array>

using world_architect::ui::MainWindow;
using world_architect::ui::MapCanvas;

class MapPanelTest final : public QObject {
    Q_OBJECT

  private slots:
    void togglesElevationFromLayersDock() {
        MainWindow window;
        window.show();
        auto *layers =
            window.findChild<QDockWidget *>(QStringLiteral("layersDock"));
        QVERIFY(layers);
        auto *toggle = layers->findChild<QCheckBox *>(
            QStringLiteral("elevationLayerVisible"));
        auto *canvas = dynamic_cast<MapCanvas *>(window.centralWidget());
        QVERIFY(toggle);
        QVERIFY(canvas);
        QVERIFY(!toggle->isEnabled());
        QTRY_VERIFY(canvas->isVisible());
        const auto frame = [canvas] { return canvas->grab().toImage(); };
        const auto background = frame();
        const std::array samples{-20.0, 0.0, 20.0, -9999.0};
        int reads = 0;
        window.setElevationLayer(
            QStringLiteral("高程"), {-20.0, 20.0},
            [&](const world_architect::rendering::ElevationLayerView &layer,
                QPainter &painter, QSize viewport, const auto &) {
                ++reads;
                layer.paintTile(painter, QRect(QPoint(), viewport), {2, 2},
                                samples, -9999.0);
            });
        QTRY_VERIFY(toggle->isChecked());
        const auto visible = frame();
        QVERIFY(visible != background);
        QCOMPARE(visible.pixel(visible.width() / 4, visible.height() / 4),
                 qRgb(0, 0, 0));
        QCOMPARE(visible.pixel(3 * visible.width() / 4, visible.height() / 4),
                 qRgb(128, 128, 128));
        QCOMPARE(visible.pixel(visible.width() / 4, 3 * visible.height() / 4),
                 qRgb(255, 255, 255));
        const QPoint indicator(8, toggle->height() / 2);
        QTest::mouseClick(toggle, Qt::LeftButton, Qt::NoModifier, indicator);
        QVERIFY(!toggle->isChecked());
        const auto beforeHiddenPaint = reads;
        QCOMPARE(frame(), background);
        QCOMPARE(reads, beforeHiddenPaint);
        QTest::mouseClick(toggle, Qt::LeftButton, Qt::NoModifier, indicator);
        QVERIFY(toggle->isChecked());
        QCOMPARE(frame(), visible);
        QVERIFY(reads > beforeHiddenPaint);
    }

    void showsGeographicPointer() {
        MainWindow window;
        window.resize(1040, 780);
        window.show();
        const auto *label =
            window.findChild<QLabel *>(QStringLiteral("mapCoordinateStatus"));
        auto *canvas = dynamic_cast<MapCanvas *>(window.centralWidget());
        QVERIFY(label);
        QVERIFY(canvas);
        const QPointF center(canvas->width() / 2.0, canvas->height() / 2.0);
        QVERIFY(center.y() > 91.0);
        const auto movePointer = [&](QPointF position) {
            QMouseEvent move(QEvent::MouseMove, position,
                             QPointF(canvas->mapToGlobal(position.toPoint())),
                             Qt::NoButton, Qt::NoButton, Qt::NoModifier);
            QApplication::sendEvent(canvas, &move);
        };

        movePointer(center + QPointF(25.0, -35.0));
        QCOMPARE(label->text(),
                 QStringLiteral("经度 25.000000°  纬度 35.000000°"));
        movePointer(center + QPointF(0.0, -91.0));
        QCOMPARE(label->text(), QStringLiteral("坐标 —"));
        movePointer(center);
        QCOMPARE(label->text(),
                 QStringLiteral("经度 0.000000°  纬度 0.000000°"));
        QEvent leave(QEvent::Leave);
        QApplication::sendEvent(canvas, &leave);
        QCOMPARE(label->text(), QStringLiteral("坐标 —"));
    }

    void updatesTaskByIdentity() {
        using world_architect::ui::TaskState;
        const QUuid first(
            QStringLiteral("6bcfed45-c059-4ef7-995c-56dc633f3a52"));
        const QUuid second(
            QStringLiteral("23f15aa8-673d-48a8-9ea6-4302e0fce17e"));
        const QString name = QStringLiteral("后台读取");
        MainWindow window;
        auto *table =
            window.findChild<QTableWidget *>(QStringLiteral("taskTable"));
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 0);
        window.showTaskUpdate({first, name, 15, TaskState::running});
        window.showTaskUpdate({second, name, 5, TaskState::running});
        window.showTaskUpdate({first, name, 65, TaskState::running});
        QCOMPARE(table->rowCount(), 2);
        QCOMPARE(table->item(0, 0)->data(Qt::UserRole).toUuid(), first);
        QCOMPARE(table->item(0, 1)->text(), QStringLiteral("65%"));
        window.showTaskUpdate({first, name, 65, TaskState::succeeded});
        window.showTaskUpdate({first, name, 70, TaskState::running});
        QCOMPARE(table->rowCount(), 2);
        QCOMPARE(table->item(0, 0)->data(Qt::UserRole).toUuid(), first);
        QCOMPARE(table->item(0, 1)->text(), QStringLiteral("100%"));
        QCOMPARE(table->item(0, 2)->text(), QStringLiteral("已完成"));
        QCOMPARE(table->item(1, 0)->data(Qt::UserRole).toUuid(), second);
        QCOMPARE(table->item(1, 1)->text(), QStringLiteral("5%"));
    }

    void displaysSelectedObjectIdentity() {
        MainWindow window;
        const auto *label = window.findChild<QLabel *>(
            QStringLiteral("selectedObjectIdentity"));
        QVERIFY(label);
        QCOMPARE(label->text(), QStringLiteral("未选择对象"));
        const QUuid first(
            QStringLiteral("6bcfed45-c059-4ef7-995c-56dc633f3a52"));
        const QUuid second(
            QStringLiteral("23f15aa8-673d-48a8-9ea6-4302e0fce17e"));
        window.setSelectedObjectId(first);
        QCOMPARE(label->text(), first.toString(QUuid::WithoutBraces));
        window.setSelectedObjectId(second);
        QCOMPARE(label->text(), second.toString(QUuid::WithoutBraces));
        window.setSelectedObjectId({});
        QCOMPARE(label->text(), QStringLiteral("未选择对象"));
    }

    void togglesLayersAtDifferentWindowSizes() {
        MainWindow window;
        window.show();
        auto *layers =
            window.findChild<QDockWidget *>(QStringLiteral("layersDock"));
        auto *canvas = dynamic_cast<MapCanvas *>(window.centralWidget());
        QVERIFY(layers);
        QVERIFY(canvas);
        QTRY_VERIFY(layers->isVisible());
        QCOMPARE(window.dockWidgetArea(layers), Qt::LeftDockWidgetArea);

        window.resize(1040, 720);
        layers->toggleViewAction()->trigger();
        QTRY_VERIFY(layers->isHidden());
        window.resize(740, 480);
        layers->toggleViewAction()->trigger();
        QTRY_VERIFY(layers->isVisible());
        QVERIFY(canvas->isVisible());

        const auto view = canvas->viewState();
        const QPoint start(30, 30);
        const QPoint end(40, 35);
        QTest::mousePress(canvas, Qt::LeftButton, Qt::NoModifier, start);
        QMouseEvent drag(QEvent::MouseMove, QPointF(end),
                         QPointF(canvas->mapToGlobal(end)), Qt::NoButton,
                         Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(canvas, &drag);
        QTest::mouseRelease(canvas, Qt::LeftButton, Qt::NoModifier, end);
        QCOMPARE(canvas->viewState().centerLongitudeDegrees,
                 view.centerLongitudeDegrees - 10.0);
        QCOMPARE(canvas->viewState().centerLatitudeDegrees,
                 view.centerLatitudeDegrees + 5.0);
    }
};

QTEST_MAIN(MapPanelTest)

#include "map_panel_test.moc"
