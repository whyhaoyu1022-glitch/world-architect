find_package(PROJ 9.6.2 EXACT CONFIG REQUIRED)

add_library(world_architect_measurements STATIC geodesic_measure.cpp geodesic_measure.h)
target_include_directories(world_architect_measurements PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(world_architect_measurements PUBLIC world_architect_geo world_architect_domain PRIVATE PROJ::proj)
