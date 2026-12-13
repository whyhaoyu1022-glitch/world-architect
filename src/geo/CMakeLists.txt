add_library(world_architect_geo STATIC
    geographic_coordinate.cpp geographic_coordinate.h
    map_projection.cpp map_projection.h projected_position.h
)
target_include_directories(world_architect_geo PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
