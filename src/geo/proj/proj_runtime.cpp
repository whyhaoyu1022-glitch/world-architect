#include "proj_context.h"

#include <string>

namespace world_architect::geo {
namespace {

std::string pathUtf8(const std::filesystem::path &path) {
    const auto text = path.u8string();
    return {reinterpret_cast<const char *>(text.data()), text.size()};
}

} // namespace

std::variant<detail::ProjContext, ProjRuntimeError>
detail::openOfflineProjContext(const std::filesystem::path &resourcesRoot) {
    if (!resourcesRoot.is_absolute()) {
        return ProjRuntimeError::databaseUnavailable;
    }
    const auto directory = resourcesRoot / "share" / "proj";
    const auto database = directory / "proj.db";
    std::error_code fileError;
    if (!std::filesystem::is_regular_file(database, fileError)) {
        return ProjRuntimeError::databaseUnavailable;
    }

    ProjContext context(proj_context_create());
    if (!context) {
        return ProjRuntimeError::initializationFailed;
    }
    proj_log_level(context.get(), PJ_LOG_NONE);
    proj_context_set_enable_network(context.get(), 0);
    if (proj_context_is_network_enabled(context.get())) {
        return ProjRuntimeError::networkEnabled;
    }

    const auto directoryUtf8 = pathUtf8(directory);
    const char *searchPaths[]{directoryUtf8.c_str()};
    proj_context_set_search_paths(context.get(), 1, searchPaths);
    const auto databaseUtf8 = pathUtf8(database);
    const char *auxiliaryDatabases[]{nullptr};
    if (!proj_context_set_database_path(context.get(), databaseUtf8.c_str(),
                                        auxiliaryDatabases, nullptr)) {
        return ProjRuntimeError::databaseUnavailable;
    }
    return context;
}

std::optional<ProjRuntimeError>
checkOfflineProj(const std::filesystem::path &resourcesRoot) {
    const auto result = detail::openOfflineProjContext(resourcesRoot);
    if (const auto *error = std::get_if<ProjRuntimeError>(&result)) {
        return *error;
    }
    auto *context = std::get<detail::ProjContext>(result).get();
    const detail::ProjObject reference(proj_create_from_database(
        context, "EPSG", "4326", PJ_CATEGORY_CRS, 0, nullptr));
    if (!reference ||
        proj_get_type(reference.get()) != PJ_TYPE_GEOGRAPHIC_2D_CRS) {
        return ProjRuntimeError::referenceCrsUnavailable;
    }
    return std::nullopt;
}

} // namespace world_architect::geo
