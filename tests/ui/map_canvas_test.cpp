#include "map_canvas.h"

#include <QTest>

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
