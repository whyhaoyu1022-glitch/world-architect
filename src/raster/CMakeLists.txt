add_library(world_architect_raster STATIC raster_grid.cpp raster_grid.h)
target_sources(world_architect_raster PRIVATE brush_footprint.cpp brush_footprint.h)
target_include_directories(world_architect_raster PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_sources(world_architect_raster PRIVATE elevation_brush.cpp elevation_brush.h)
