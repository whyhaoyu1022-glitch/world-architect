#include "geographic_coordinate.h"

#include <cmath>
#include <utility>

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

GeographicCoordinate::GeographicCoordinate(
    double longitudeDegrees, double latitudeDegrees,
    std::optional<double> elevationMeters, std::string verticalDatumId)
    : longitudeDegrees_(longitudeDegrees), latitudeDegrees_(latitudeDegrees),
      elevationMeters_(elevationMeters),
      verticalDatumId_(std::move(verticalDatumId)) {}

std::variant<GeographicCoordinate, CoordinateError>
GeographicCoordinate::create(double longitudeDegrees, double latitudeDegrees,
                             std::optional<double> elevationMeters,
                             std::string verticalDatumId) {
    const auto longitude = normalizeLongitude(longitudeDegrees);
    if (const auto *error = std::get_if<CoordinateError>(&longitude)) {
        return *error;
    }
    const auto latitude = validateLatitude(latitudeDegrees);
    if (const auto *error = std::get_if<CoordinateError>(&latitude)) {
        return *error;
    }
    if (elevationMeters && !std::isfinite(*elevationMeters)) {
        return CoordinateError{CoordinateField::elevation,
                               CoordinateErrorCode::nonFinite};
    }
    return GeographicCoordinate(std::get<double>(longitude),
                                std::get<double>(latitude), elevationMeters,
                                std::move(verticalDatumId));
}

std::variant<ReferencedElevation, CoordinateError>
GeographicCoordinate::referencedElevation() const {
    if (!elevationMeters_) {
        return CoordinateError{CoordinateField::elevation,
                               CoordinateErrorCode::missingValue};
    }
    if (verticalDatumId_.find_first_not_of(" \t\r\n\v\f") ==
        std::string::npos) {
        return CoordinateError{CoordinateField::verticalDatum,
                               CoordinateErrorCode::missingValue};
    }
    return ReferencedElevation{*elevationMeters_, verticalDatumId_};
}

} // namespace world_architect::geo
