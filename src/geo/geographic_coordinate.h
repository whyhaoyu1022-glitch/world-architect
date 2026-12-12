#pragma once

#include <optional>
#include <string>
#include <variant>

namespace world_architect::geo {

enum class CoordinateField { longitude, latitude, elevation, verticalDatum };
enum class CoordinateErrorCode { nonFinite, outOfRange, missingValue };

struct CoordinateError {
    CoordinateField field;
    CoordinateErrorCode code;

    bool operator==(const CoordinateError &) const = default;
};

using AngleResult = std::variant<double, CoordinateError>;

// Input and output are in degrees. Finite inputs wrap to [-180, 180).
[[nodiscard]] AngleResult normalizeLongitude(double degrees) noexcept;
// Latitude is in degrees and must already be within [-90, 90].
[[nodiscard]] AngleResult validateLatitude(double degrees) noexcept;

struct ReferencedElevation {
    double meters;
    std::string verticalDatumId;
};

class GeographicCoordinate {
  public:
    [[nodiscard]] static std::variant<GeographicCoordinate, CoordinateError>
    create(double longitudeDegrees, double latitudeDegrees,
           std::optional<double> elevationMeters = std::nullopt,
           std::string verticalDatumId = {});

    [[nodiscard]] double longitudeDegrees() const noexcept {
        return longitudeDegrees_;
    }
    [[nodiscard]] double latitudeDegrees() const noexcept {
        return latitudeDegrees_;
    }
    [[nodiscard]] std::optional<double> elevationMeters() const noexcept {
        return elevationMeters_;
    }
    [[nodiscard]] std::variant<ReferencedElevation, CoordinateError>
    referencedElevation() const;

  private:
    GeographicCoordinate(double longitudeDegrees, double latitudeDegrees,
                         std::optional<double> elevationMeters,
                         std::string verticalDatumId);

    double longitudeDegrees_;
    double latitudeDegrees_;
    std::optional<double> elevationMeters_;
    std::string verticalDatumId_;
};

} // namespace world_architect::geo
