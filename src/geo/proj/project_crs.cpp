#include "project_crs.h"

#include "proj_context.h"

#include <QByteArray>

#include <utility>

namespace world_architect::geo {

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

} // namespace world_architect::geo
