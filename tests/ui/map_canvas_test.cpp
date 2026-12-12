#include "map_canvas.h"

#include <QApplication>
#include <QMouseEvent>
#include <QTest>

#include <cmath>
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
    void preservesZoomAnchor() {
        const MapViewState original{170.0, 30.0, 2.0};
        auto renderer = std::make_unique<TestRenderer>();
        const auto *observed = renderer.get();
        MapCanvas canvas(nullptr, std::move(renderer), original);
        canvas.resize(400, 300);
        canvas.show();
        QTRY_COMPARE(observed->lastViewport, QSize(400, 300));

        const QPoint anchor(250, 165);
        QWheelEvent wheel(QPointF(anchor), QPointF(canvas.mapToGlobal(anchor)),
                          QPoint(), QPoint(0, 120), Qt::NoButton,
                          Qt::NoModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(&canvas, &wheel);
        QTRY_VERIFY(observed->lastView.pixelsPerDegree >
                    original.pixelsPerDegree);
        const auto &zoomed = observed->lastView;
        // At the initial view the anchor is (-165 degrees, 22.5 degrees).
        constexpr double longitude = -165.0;
        constexpr double latitude = 22.5;
        const double expectedX =
            200.0 +
            std::remainder(longitude - zoomed.centerLongitudeDegrees, 360.0) *
                zoomed.pixelsPerDegree;
        const double expectedY =
            150.0 -
            (latitude - zoomed.centerLatitudeDegrees) * zoomed.pixelsPerDegree;
        QVERIFY(std::abs(expectedX - anchor.x()) <= 1.0);
        QVERIFY(std::abs(expectedY - anchor.y()) <= 1.0);
    }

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
