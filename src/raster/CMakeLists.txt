add_library(world_architect_raster STATIC raster_grid.cpp raster_grid.h)
target_include_directories(world_architect_raster PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_sources(world_architect_raster PRIVATE raster_tile_cache.cpp raster_tile_cache.h)
target_sources(world_architect_raster PRIVATE raster_overview.cpp raster_overview.h)
