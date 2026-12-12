#include "main_window.h"
#include "map_canvas.h"

#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QLabel>
#include <QMouseEvent>
#include <QTest>

using world_architect::ui::MainWindow;
using world_architect::ui::MapCanvas;

class MapPanelTest final : public QObject {
    Q_OBJECT

  private slots:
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
