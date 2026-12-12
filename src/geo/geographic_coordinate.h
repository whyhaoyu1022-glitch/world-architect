#pragma once

#include <variant>

namespace world_architect::geo {

enum class CoordinateField { longitude };
enum class CoordinateErrorCode { nonFinite };

struct CoordinateError {
    CoordinateField field;
    CoordinateErrorCode code;

    bool operator==(const CoordinateError &) const = default;
};

using AngleResult = std::variant<double, CoordinateError>;

// Input and output are in degrees. Finite inputs wrap to [-180, 180).
[[nodiscard]] AngleResult normalizeLongitude(double degrees) noexcept;

} // namespace world_architect::geo
