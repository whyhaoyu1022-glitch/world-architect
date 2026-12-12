#pragma once

#include <variant>

namespace world_architect::geo {

enum class CoordinateField { longitude, latitude };
enum class CoordinateErrorCode { nonFinite, outOfRange };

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

} // namespace world_architect::geo
