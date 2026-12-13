#include "raster_overview.h"

#include <algorithm>
#include <cmath>

namespace world_architect::raster {

int selectRasterOverview(RasterSize fullSize,
                         std::span<const RasterOverview> overviews,
                         double sourcePixelsPerDisplayPixel) {
    if (fullSize.columns <= 0 || fullSize.rows <= 0 ||
        !std::isfinite(sourcePixelsPerDisplayPixel) ||
        sourcePixelsPerDisplayPixel <= 1.0) {
        return 0;
    }

    int selected = 0;
    double selectedScale = 1.0;
    for (const auto &overview : overviews) {
        if (overview.level <= 0 || overview.size.columns <= 0 ||
            overview.size.rows <= 0 ||
            overview.size.columns > fullSize.columns ||
            overview.size.rows > fullSize.rows) {
            continue;
        }
        const double scale =
            std::max(double(fullSize.columns) / overview.size.columns,
                     double(fullSize.rows) / overview.size.rows);
        if (scale <= sourcePixelsPerDisplayPixel &&
            (scale > selectedScale ||
             (scale == selectedScale && overview.level < selected))) {
            selected = overview.level;
            selectedScale = scale;
        }
    }
    return selected;
}

} // namespace world_architect::raster
