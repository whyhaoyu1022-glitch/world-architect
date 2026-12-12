#include "map_canvas.h"

#include <QApplication>
#include <QMouseEvent>
#include <QTest>

#include <utility>

using world_architect::geo::MapViewState;
using world_architect::ui::MapCanvas;
using world_architect::ui::MapRenderer;

namespace {

class TestRenderer final : public MapRenderer {
  public:
    void render(QPainter &, QSize viewport, const MapViewState &view) override {
        lastViewport = viewport;
        lastView = view;
    }

    QSize lastViewport;
    MapViewState lastView;
};

} // namespace

class MapCanvasTest final : public QObject {
    Q_OBJECT

  private slots:
    void pansOnlyViewState() {
        const MapViewState original{16.25, -18.5, 2.0};
        auto renderer = std::make_unique<TestRenderer>();
        const auto *observed = renderer.get();
        MapCanvas canvas(nullptr, std::move(renderer), original);
        canvas.resize(320, 240);
        canvas.show();
        QTRY_COMPARE(observed->lastViewport, QSize(320, 240));

        const QPoint start(90, 80);
        const QPoint end(130, 110);
        QTest::mousePress(&canvas, Qt::LeftButton, Qt::NoModifier, start);
        QMouseEvent drag(QEvent::MouseMove, QPointF(end),
                         QPointF(canvas.mapToGlobal(end)), Qt::NoButton,
                         Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&canvas, &drag);
        QTest::mouseRelease(&canvas, Qt::LeftButton, Qt::NoModifier, end);

        const MapViewState expected{-3.75, -3.5, 2.0};
        QTRY_VERIFY(observed->lastView == expected);
        QMouseEvent hover(QEvent::MouseMove, QPointF(start),
                          QPointF(canvas.mapToGlobal(start)), Qt::NoButton,
                          Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(&canvas, &hover);
        canvas.grab();
        QVERIFY(observed->lastView == expected);
    }

    void passesResizedViewport() {
        const MapViewState original{16.25, -18.5, 2.0};
        auto renderer = std::make_unique<TestRenderer>();
        const auto *observed = renderer.get();
        MapCanvas canvas(nullptr, std::move(renderer), original);
        canvas.resize(320, 240);
        canvas.show();
        QTRY_COMPARE(observed->lastViewport, QSize(320, 240));
        QVERIFY(observed->lastView == original);

        canvas.resize(640, 360);
        QTRY_COMPARE(observed->lastViewport, QSize(640, 360));
        QVERIFY(observed->lastView == original);
    }
};

QTEST_MAIN(MapCanvasTest)

#include "map_canvas_test.moc"
