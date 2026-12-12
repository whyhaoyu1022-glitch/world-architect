add_library(world_architect_rendering STATIC elevation_grayscale.cpp elevation_grayscale.h)
target_include_directories(world_architect_rendering PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(world_architect_rendering PUBLIC Qt6::Gui)
