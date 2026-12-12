add_executable(world_architect_ui_tests main_window_test.cpp)
target_link_libraries(world_architect_ui_tests PRIVATE world_architect_ui Qt6::Test)
set_target_properties(world_architect_ui_tests PROPERTIES AUTOMOC ON)

add_test(NAME ui.main_window COMMAND world_architect_ui_tests)
set_tests_properties(ui.main_window PROPERTIES
    TIMEOUT 20
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Widgets>"
    ENVIRONMENT "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Widgets>/../plugins/platforms"
)

add_executable(world_architect_dem_preview_tests dem_preview_test.cpp)
target_link_libraries(world_architect_dem_preview_tests PRIVATE world_architect_app Qt6::Widgets Qt6::Test)
set_target_properties(world_architect_dem_preview_tests PROPERTIES AUTOMOC ON)
add_dependencies(world_architect_dem_preview_tests world_architect_proj_assets)
configure_file(../testdata/dem/reference.tif dem-reference.tif COPYONLY)
configure_file(../testdata/dem/no-reference.tif dem-no-reference.tif COPYONLY)
add_test(NAME ui.dem_import_preview COMMAND world_architect_dem_preview_tests)
set_tests_properties(ui.dem_import_preview PROPERTIES
    TIMEOUT 20
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Widgets>"
    ENVIRONMENT "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Widgets>/../plugins/platforms;PROJ_DATA=${WORLD_ARCHITECT_PROJ_STAGE}/share/proj"
)
