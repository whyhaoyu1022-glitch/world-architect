#include "project_crs.h"

#include "proj_context.h"

#include <QByteArray>

#include <cmath>
#include <string_view>
#include <utility>

namespace world_architect::geo {
namespace {

std::optional<std::pair<double, double>>
projectedAxisScales(PJ_CONTEXT *context, const PJ *target) {
    const detail::ProjObject axes(
        proj_crs_get_coordinate_system(context, target));
    if (!axes || proj_cs_get_axis_count(context, axes.get()) != 2) {
        return std::nullopt;
    }

    double east = 0.0;
    double north = 0.0;
    for (int axis = 0; axis < 2; ++axis) {
        const char *direction = nullptr;
        double scale = 0.0;
        if (!proj_cs_get_axis_info(context, axes.get(), axis, nullptr, nullptr,
                                   &direction, &scale, nullptr, nullptr,
                                   nullptr) ||
            !direction || !std::isfinite(scale) || scale <= 0.0) {
            return std::nullopt;
        }
        if (std::string_view(direction) == "east") {
            east = scale;
        } else if (std::string_view(direction) == "north") {
            north = scale;
        }
    }
    if (east == 0.0 || north == 0.0) {
        return std::nullopt;
    }
    return std::pair{east, north};
}

} // namespace

struct ProjectCrs::State {
    detail::ProjContext context;
    detail::ProjObject crs;
    QUuid planetId;
    QString wkt2;
};

ProjectCrs::ProjectCrs(std::unique_ptr<State> state)
    : state_(std::move(state)) {}
ProjectCrs::ProjectCrs(ProjectCrs &&) noexcept = default;
ProjectCrs &ProjectCrs::operator=(ProjectCrs &&) noexcept = default;
ProjectCrs::~ProjectCrs() = default;

std::variant<ProjectCrs, ProjectCrsError>
ProjectCrs::read(const std::filesystem::path &resourcesRoot,
                 const domain::PlanetDefinition &planet) {
    const auto text = planet.crsDefinition.toUtf8();
    if (text.isEmpty() || text.contains('\0')) {
        return ProjectCrsError{ProjectCrsErrorCode::invalidDefinition};
    }

    auto available = detail::openOfflineProjContext(resourcesRoot);
    if (const auto *error = std::get_if<ProjRuntimeError>(&available)) {
        return ProjectCrsError{ProjectCrsErrorCode::runtimeUnavailable, *error};
    }
    auto context = std::get<detail::ProjContext>(std::move(available));
    const auto dialect =
        proj_context_guess_wkt_dialect(context.get(), text.constData());
    if (dialect != PJ_GUESSED_WKT2_2019 && dialect != PJ_GUESSED_WKT2_2015) {
        return ProjectCrsError{ProjectCrsErrorCode::invalidDefinition};
    }

    const char *options[]{"STRICT=YES", nullptr};
    PROJ_STRING_LIST grammarErrors = nullptr;
    detail::ProjObject crs(proj_create_from_wkt(
        context.get(), text.constData(), options, nullptr, &grammarErrors));
    const bool hasGrammarErrors = grammarErrors && grammarErrors[0];
    proj_string_list_destroy(grammarErrors);
    if (!crs || hasGrammarErrors) {
        return ProjectCrsError{ProjectCrsErrorCode::invalidDefinition};
    }
    if (!proj_is_crs(crs.get())) {
        return ProjectCrsError{
            ProjectCrsErrorCode::notCoordinateReferenceSystem};
    }

    return ProjectCrs(std::make_unique<State>(State{
        std::move(context), std::move(crs), planet.id, planet.crsDefinition}));
}

const QUuid &ProjectCrs::planetId() const noexcept { return state_->planetId; }

const QString &ProjectCrs::wkt2() const noexcept { return state_->wkt2; }

std::variant<ProjectedPosition, CrsTransformError>
ProjectCrs::project(const GeographicCoordinate &point,
                    const QString &targetDefinition) const {
    if (proj_get_type(state_->crs.get()) != PJ_TYPE_GEOGRAPHIC_2D_CRS) {
        return CrsTransformError::unsupportedAxes;
    }

    auto *context = state_->context.get();
    const auto text = targetDefinition.toUtf8();
    if (text.isEmpty() || text.contains('\0')) {
        return CrsTransformError::invalidTarget;
    }
    const detail::ProjObject target(proj_create(context, text.constData()));
    if (!target || proj_get_type(target.get()) != PJ_TYPE_PROJECTED_CRS) {
        return CrsTransformError::invalidTarget;
    }

    const auto scales = projectedAxisScales(context, target.get());
    if (!scales) {
        return CrsTransformError::unsupportedAxes;
    }
    const detail::ProjObject official(proj_create_crs_to_crs_from_pj(
        context, state_->crs.get(), target.get(), nullptr, nullptr));
    if (!official) {
        return CrsTransformError::operationUnavailable;
    }
    const detail::ProjObject normalized(
        proj_normalize_for_visualization(context, official.get()));
    if (!normalized) {
        return CrsTransformError::operationUnavailable;
    }
    if (!proj_degree_input(normalized.get(), PJ_FWD)) {
        return CrsTransformError::unsupportedAxes;
    }

    const PJ_COORD input =
        proj_coord(point.longitudeDegrees(), point.latitudeDegrees(), 0.0, 0.0);
    const auto output = proj_trans(normalized.get(), PJ_FWD, input);
    const ProjectedPosition position{output.xy.x * scales->first,
                                     output.xy.y * scales->second};
    if (proj_errno(normalized.get()) != 0 ||
        !std::isfinite(position.eastingMeters) ||
        !std::isfinite(position.northingMeters)) {
        return CrsTransformError::transformFailed;
    }
    return position;
}

} // namespace world_architect::geo
