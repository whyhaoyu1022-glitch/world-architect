#pragma once

#include <QString>

#include <functional>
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

struct DemPreviewConfirmation {
    QString crsWkt;
    QString elevationUnit;
    double metersPerUnit;
};

using DemCrsParser = std::function<std::optional<QString>(const QString &)>;

[[nodiscard]] std::optional<DemPreviewConfirmation>
confirmDemPreview(QWidget &parent, const DemPreview &preview,
                  const DemCrsParser &parseCrs);

} // namespace world_architect::ui
