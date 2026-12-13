find_package(GDAL 3.11.0 EXACT CONFIG REQUIRED)

add_library(world_architect_import_export STATIC
    geotiff_metadata.cpp geotiff_metadata.h
    geotiff_export.cpp geotiff_export.h gdal_drivers.h
)
target_include_directories(world_architect_import_export PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(world_architect_import_export PUBLIC Qt6::Core PRIVATE GDAL::GDAL)
