#pragma once

#include "proj_runtime.h"

#include <proj.h>

#include <memory>
#include <variant>

namespace world_architect::geo::detail {

struct ProjContextDeleter {
    void operator()(PJ_CONTEXT *context) const noexcept {
        proj_context_destroy(context);
    }
};

struct ProjObjectDeleter {
    void operator()(PJ *object) const noexcept { proj_destroy(object); }
};

using ProjContext = std::unique_ptr<PJ_CONTEXT, ProjContextDeleter>;
using ProjObject = std::unique_ptr<PJ, ProjObjectDeleter>;

[[nodiscard]] std::variant<ProjContext, ProjRuntimeError>
openOfflineProjContext(const std::filesystem::path &resourcesRoot);

} // namespace world_architect::geo::detail
