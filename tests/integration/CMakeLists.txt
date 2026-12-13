add_executable(world_architect_logging_tests application_logging_test.cpp)
target_link_libraries(world_architect_logging_tests PRIVATE world_architect_app world_architect_ui Qt6::Test)
set_target_properties(world_architect_logging_tests PROPERTIES AUTOMOC ON)

add_test(NAME integration.app_logging.lifecycle
    COMMAND world_architect_logging_tests recordsStartupAndNormalExit)
add_test(NAME integration.app_logging.recoverable_error_and_privacy
    COMMAND world_architect_logging_tests reportsRecoverableErrorWithoutPrivateDetails)
add_test(NAME integration.app_logging.unavailable_directory
    COMMAND world_architect_logging_tests continuesWithoutLogDirectory)

set_tests_properties(
    integration.app_logging.lifecycle
    integration.app_logging.recoverable_error_and_privacy
    integration.app_logging.unavailable_directory
    PROPERTIES
    TIMEOUT 20
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Widgets>"
    ENVIRONMENT "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Widgets>/../plugins/platforms"
)

add_executable(world_architect_proj_probe proj_runtime_probe.cpp)
target_link_libraries(world_architect_proj_probe PRIVATE world_architect_proj Qt6::Core)
add_dependencies(world_architect_proj_probe world_architect_proj_assets)
add_custom_command(TARGET world_architect_proj_probe POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:world_architect_proj_probe>" "${WORLD_ARCHITECT_PROJ_STAGE}"
    VERBATIM
)
add_test(NAME integration.proj.offline_runtime
    COMMAND "${WORLD_ARCHITECT_PROJ_STAGE}/$<TARGET_FILE_NAME:world_architect_proj_probe>")
set_tests_properties(integration.proj.offline_runtime PROPERTIES
    TIMEOUT 20
    ENVIRONMENT "PROJ_DATA=unavailable-proj-data;PROJ_LIB=unavailable-proj-data;PROJ_NETWORK=ON"
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
)

add_executable(world_architect_project_crs_tests project_crs_test.cpp)
target_link_libraries(world_architect_project_crs_tests PRIVATE
    world_architect_proj world_architect_storage Catch2::Catch2WithMain
)
add_dependencies(world_architect_project_crs_tests world_architect_proj_assets)
add_test(NAME integration.proj.project_crs COMMAND world_architect_project_crs_tests "[project-crs]")
add_test(NAME integration.proj.axis_order_and_units COMMAND world_architect_project_crs_tests "[axis-order]")
set_tests_properties(integration.proj.project_crs integration.proj.axis_order_and_units PROPERTIES
    TIMEOUT 20
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    ENVIRONMENT "WORLD_ARCHITECT_PROJ_RESOURCES=${WORLD_ARCHITECT_PROJ_STAGE}"
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
)

add_executable(world_architect_manifest_tests project_manifest_test.cpp)
target_link_libraries(world_architect_manifest_tests PRIVATE world_architect_storage Catch2::Catch2)
target_compile_definitions(world_architect_manifest_tests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
configure_file(../testdata/project-manifest-v1.json project-manifest-v1.json COPYONLY)

add_test(NAME integration.project_manifest.default_and_fixture
    COMMAND world_architect_manifest_tests "[manifest-default]")
add_test(NAME integration.project_manifest.custom_planets
    COMMAND world_architect_manifest_tests "[manifest-custom]")
add_test(NAME integration.project_manifest.rejects_invalid_files
    COMMAND world_architect_manifest_tests "[manifest-invalid]")
add_test(NAME integration.project_manifest.atomic_save
    COMMAND world_architect_manifest_tests "[manifest-atomic]")
add_test(NAME integration.project_manifest.backup
    COMMAND world_architect_manifest_tests "[manifest-backup]")

set_tests_properties(
    integration.project_manifest.default_and_fixture
    integration.project_manifest.custom_planets
    integration.project_manifest.rejects_invalid_files
    integration.project_manifest.atomic_save
    integration.project_manifest.backup
    PROPERTIES
    TIMEOUT 20
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
)

add_executable(world_architect_geotiff_tests geotiff_metadata_test.cpp)
target_link_libraries(world_architect_geotiff_tests PRIVATE
    world_architect_import_export Catch2::Catch2WithMain
)
configure_file(../testdata/dem/reference.tif dem-reference.tif COPYONLY)
configure_file(../testdata/dem/no-reference.tif dem-no-reference.tif COPYONLY)
configure_file(../testdata/dem/tiled-edge.tif dem-tiled-edge.tif COPYONLY)
add_dependencies(world_architect_geotiff_tests world_architect_proj_assets)
add_test(NAME integration.geotiff.dimensions
    COMMAND world_architect_geotiff_tests "[geotiff-dimensions]")
add_test(NAME integration.geotiff.crs
    COMMAND world_architect_geotiff_tests "[geotiff-crs]")
add_test(NAME integration.geotiff.affine
    COMMAND world_architect_geotiff_tests "[geotiff-affine]")
add_test(NAME integration.geotiff.unit
    COMMAND world_architect_geotiff_tests "[geotiff-unit]")
add_test(NAME integration.geotiff.nodata
    COMMAND world_architect_geotiff_tests "[geotiff-nodata]")
add_test(NAME integration.geotiff.edge_tile
    COMMAND world_architect_geotiff_tests "[geotiff-edge-tile]")
set_tests_properties(
    integration.geotiff.dimensions integration.geotiff.crs integration.geotiff.affine integration.geotiff.unit integration.geotiff.nodata integration.geotiff.edge_tile
    PROPERTIES
    TIMEOUT 20
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    ENVIRONMENT "PROJ_DATA=${WORLD_ARCHITECT_PROJ_STAGE}/share/proj"
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
)

add_executable(world_architect_geotiff_release_probe geotiff_release_probe.cpp)
target_link_libraries(world_architect_geotiff_release_probe PRIVATE world_architect_import_export)

find_package(GDAL 3.11.0 EXACT CONFIG REQUIRED)
target_sources(world_architect_geotiff_tests PRIVATE geotiff_export_test.cpp)
target_link_libraries(world_architect_geotiff_tests PRIVATE GDAL::GDAL)
add_test(NAME integration.geotiff.export
    COMMAND world_architect_geotiff_tests "[geotiff-export]")
set_tests_properties(integration.geotiff.export PROPERTIES
    TIMEOUT 20
    ENVIRONMENT "PROJ_DATA=${WORLD_ARCHITECT_PROJ_STAGE}/share/proj"
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
)
