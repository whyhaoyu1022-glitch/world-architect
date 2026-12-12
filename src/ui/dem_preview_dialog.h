#pragma once

#include <QString>

#include <optional>

class QWidget;

namespace world_architect::ui {

struct DemPreview {
    int columns;
    int rows;
    int bands;
    std::optional<QString> crsWkt;
    QString sourceUnit;
    std::optional<double> metersPerUnit;
    std::optional<double> noData;
};

[[nodiscard]] bool confirmDemPreview(QWidget &parent,
                                     const DemPreview &preview);

} // namespace world_architect::ui
