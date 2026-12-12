#pragma once

#include <filesystem>
#include <optional>

namespace world_architect::geo {

enum class ProjRuntimeError {
    databaseUnavailable,
    initializationFailed,
    networkEnabled,
    referenceCrsUnavailable
};

// resourcesRoot is the directory containing the executable and its bundled
// share/proj directory.
[[nodiscard]] std::optional<ProjRuntimeError>
checkOfflineProj(const std::filesystem::path &resourcesRoot);

} // namespace world_architect::geo
