add_library(world_architect_domain STATIC
    planet_definition.cpp planet_definition.h
    project_manifest.cpp project_manifest.h
)
target_include_directories(world_architect_domain PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(world_architect_domain PUBLIC Qt6::Core)
