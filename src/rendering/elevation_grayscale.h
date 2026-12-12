#pragma once

#include <QImage>
#include <QSize>

#include <optional>
#include <span>

namespace world_architect::rendering {

struct GrayscaleRange {
    double minimum;
    double maximum;
};

[[nodiscard]] QImage
renderElevationGrayscale(QSize size, std::span<const double> values,
                         GrayscaleRange range,
                         std::optional<double> noData = std::nullopt);

} // namespace world_architect::rendering
