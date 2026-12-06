add_library(world_architect_logging STATIC application_log.cpp application_log.h)
target_include_directories(world_architect_logging PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

# Compile the logging stack here so the Qt Release bundle needs no additional DLLs.
target_compile_definitions(world_architect_logging PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN SPDLOG_WCHAR_FILENAMES)
target_link_libraries(world_architect_logging PRIVATE
    $<COMPILE_ONLY:spdlog::spdlog_header_only>
    fmt::fmt-header-only
)
