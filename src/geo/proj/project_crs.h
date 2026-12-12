#pragma once

#include "geographic_coordinate.h"
#include "planet_definition.h"
#include "proj_runtime.h"
#include "projected_position.h"

#include <memory>
#include <variant>

namespace world_architect::geo {

enum class ProjectCrsErrorCode {
    runtimeUnavailable,
    invalidDefinition,
    notCoordinateReferenceSystem
};

struct ProjectCrsError {
    ProjectCrsErrorCode code;
    std::optional<ProjRuntimeError> runtimeError = {};
};

enum class CrsTransformError {
    invalidTarget,
    unsupportedAxes,
    operationUnavailable,
    transformFailed
};

// Owns the project CRS and its offline context. Use an instance from one thread
// at a time.
class ProjectCrs final {
  public:
    ProjectCrs(ProjectCrs &&) noexcept;
    ProjectCrs &operator=(ProjectCrs &&) noexcept;
    ~ProjectCrs();

    [[nodiscard]] static std::variant<ProjectCrs, ProjectCrsError>
    read(const std::filesystem::path &resourcesRoot,
         const domain::PlanetDefinition &planet);

    [[nodiscard]] const QUuid &planetId() const noexcept;
    [[nodiscard]] const QString &wkt2() const noexcept;
    // The current CRS must be geographic and use degrees. The target must be a
    // 2D projected CRS.
    [[nodiscard]] std::variant<ProjectedPosition, CrsTransformError>
    project(const GeographicCoordinate &point,
            const QString &targetDefinition) const;

  private:
    struct State;
    explicit ProjectCrs(std::unique_ptr<State> state);
    std::unique_ptr<State> state_;
};

} // namespace world_architect::geo
