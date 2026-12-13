#include "elevation_grayscale.h"

#include <algorithm>
#include <cmath>

namespace world_architect::rendering {
namespace {

int shade(double sample, GrayscaleRange range) {
    if (range.minimum == range.maximum) {
        return 128;
    }
    const double value = std::clamp(sample, range.minimum, range.maximum);
    const double scale =
        std::isfinite(range.maximum - range.minimum) ? 1.0 : 0.5;
    const double minimum = range.minimum * scale;
    const double fraction =
        (value * scale - minimum) / (range.maximum * scale - minimum);
    return static_cast<int>(std::lround(fraction * 255.0));
}

} // namespace

QImage renderElevationGrayscale(QSize size, std::span<const double> values,
                                GrayscaleRange range,
                                std::optional<double> noData) {
    if (size.isEmpty() || !std::isfinite(range.minimum) ||
        !std::isfinite(range.maximum) || range.minimum > range.maximum ||
        values.size() !=
            static_cast<std::size_t>(size.width()) * size.height()) {
        return {};
    }
    QImage image(size, QImage::Format_ARGB32);
    if (image.isNull()) {
        return image;
    }
    for (int y = 0; y < size.height(); ++y) {
        auto *pixels = reinterpret_cast<QRgb *>(image.scanLine(y));
        const auto offset = static_cast<std::size_t>(y) * size.width();
        for (int x = 0; x < size.width(); ++x) {
            const double value = values[offset + x];
            if (!std::isfinite(value) || (noData && value == *noData)) {
                pixels[x] = qRgba(0, 0, 0, 0);
            } else {
                const int intensity = shade(value, range);
                pixels[x] = qRgb(intensity, intensity, intensity);
            }
        }
    }
    return image;
}

} // namespace world_architect::rendering
