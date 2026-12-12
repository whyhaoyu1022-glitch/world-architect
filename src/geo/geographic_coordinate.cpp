#include "geographic_coordinate.h"

#include <cmath>

namespace world_architect::geo {

AngleResult normalizeLongitude(double degrees) noexcept {
    if (!std::isfinite(degrees)) {
        return CoordinateError{CoordinateField::longitude,
                               CoordinateErrorCode::nonFinite};
    }

    double wrapped = std::fmod(degrees, 360.0);
    if (wrapped >= 180.0) {
        wrapped -= 360.0;
    } else if (wrapped < -180.0) {
        wrapped += 360.0;
    }
    return wrapped == 0.0 ? 0.0 : wrapped;
}

AngleResult validateLatitude(double degrees) noexcept {
    if (!std::isfinite(degrees)) {
        return CoordinateError{CoordinateField::latitude,
                               CoordinateErrorCode::nonFinite};
    }
    if (degrees < -90.0 || degrees > 90.0) {
        return CoordinateError{CoordinateField::latitude,
                               CoordinateErrorCode::outOfRange};
    }
    return degrees;
}

} // namespace world_architect::geo
