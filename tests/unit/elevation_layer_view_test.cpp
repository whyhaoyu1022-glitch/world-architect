#include "elevation_layer_view.h"

#include <QPainter>

#include <catch2/catch_test_macros.hpp>

#include <array>

using namespace world_architect::rendering;

TEST_CASE("Toggling a layer removes its drawing and restores the same pixels",
          "[elevation-layer-visibility]") {
    const std::array samples{-20.0, 0.0, 20.0, -9999.0};
    ElevationLayerView layer({-20.0, 20.0});
    const QRgb background = qRgb(21, 42, 63);
    const auto paint = [&] {
        QImage canvas(2, 2, QImage::Format_ARGB32);
        canvas.fill(background);
        QPainter painter(&canvas);
        layer.paintTile(painter, canvas.rect(), {2, 2}, samples, -9999.0);
        painter.end();
        return canvas;
    };

    REQUIRE(layer.isVisible());
    const auto visible = paint();
    CHECK(visible.pixel(0, 0) == qRgb(0, 0, 0));
    CHECK(visible.pixel(1, 0) == qRgb(128, 128, 128));
    CHECK(visible.pixel(0, 1) == qRgb(255, 255, 255));
    CHECK(visible.pixel(1, 1) == background);

    layer.setVisible(false);
    CHECK_FALSE(layer.isVisible());
    const auto hidden = paint();
    CHECK(hidden.pixel(0, 0) == background);
    CHECK(hidden.pixel(1, 0) == background);
    CHECK(hidden.pixel(0, 1) == background);
    CHECK(hidden.pixel(1, 1) == background);

    layer.setVisible(true);
    CHECK(layer.isVisible());
    CHECK(paint() == visible);
    const std::array originalSamples{-20.0, 0.0, 20.0, -9999.0};
    CHECK(samples == originalSamples);
}
