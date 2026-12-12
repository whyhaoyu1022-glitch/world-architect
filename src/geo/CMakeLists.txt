add_library(world_architect_geo STATIC geographic_coordinate.cpp geographic_coordinate.h)
target_include_directories(world_architect_geo PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
