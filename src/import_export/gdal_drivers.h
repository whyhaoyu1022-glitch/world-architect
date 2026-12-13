#pragma once
#include <gdal.h>
#include <mutex>

namespace world_architect::import_export::detail {
inline void registerDrivers() {
    static std::once_flag registered;
    std::call_once(registered, GDALAllRegister);
}
} // namespace world_architect::import_export::detail
