add_executable(world_architect_ui_tests main_window_test.cpp)
target_link_libraries(world_architect_ui_tests PRIVATE world_architect_ui Qt6::Test)
set_target_properties(world_architect_ui_tests PROPERTIES AUTOMOC ON)

add_test(NAME ui.main_window COMMAND world_architect_ui_tests)
set_tests_properties(ui.main_window PROPERTIES
    TIMEOUT 20
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Widgets>"
    ENVIRONMENT "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Widgets>/../plugins/platforms"
)

add_executable(world_architect_map_view_tests map_canvas_test.cpp)
target_link_libraries(world_architect_map_view_tests PRIVATE world_architect_ui Qt6::Test)
set_target_properties(world_architect_map_view_tests PROPERTIES AUTOMOC ON)

add_test(NAME ui.map_canvas_resize COMMAND world_architect_map_view_tests passesResizedViewport)
add_test(NAME ui.map_canvas_pan COMMAND world_architect_map_view_tests pansOnlyViewState)
add_test(NAME ui.map_canvas_anchor_zoom COMMAND world_architect_map_view_tests preservesZoomAnchor)
set_tests_properties(ui.map_canvas_resize ui.map_canvas_pan ui.map_canvas_anchor_zoom PROPERTIES
    TIMEOUT 20
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Widgets>"
    ENVIRONMENT "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Widgets>/../plugins/platforms"
)

add_executable(world_architect_map_panel_tests map_panel_test.cpp)
target_link_libraries(world_architect_map_panel_tests PRIVATE world_architect_ui Qt6::Test)
set_target_properties(world_architect_map_panel_tests PROPERTIES AUTOMOC ON)

add_test(NAME ui.layers_dock COMMAND world_architect_map_panel_tests togglesLayersAtDifferentWindowSizes)
add_test(NAME ui.attribute_identity COMMAND world_architect_map_panel_tests displaysSelectedObjectIdentity)
add_test(NAME ui.task_identity COMMAND world_architect_map_panel_tests updatesTaskByIdentity)
add_test(NAME ui.coordinate_status COMMAND world_architect_map_panel_tests showsGeographicPointer)
add_test(NAME ui.elevation_layer_visibility COMMAND world_architect_map_panel_tests togglesElevationFromLayersDock)
set_tests_properties(ui.elevation_layer_visibility ui.layers_dock ui.attribute_identity ui.task_identity ui.coordinate_status PROPERTIES
    TIMEOUT 20
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Widgets>"
    ENVIRONMENT "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Widgets>/../plugins/platforms"
)

add_executable(world_architect_project_menu_tests project_menu_test.cpp)
target_link_libraries(world_architect_project_menu_tests PRIVATE
    world_architect_app world_architect_project_session world_architect_ui Qt6::Test)
set_target_properties(world_architect_project_menu_tests PROPERTIES AUTOMOC ON)

add_test(NAME ui.new_project COMMAND world_architect_project_menu_tests createsNamedProjectFromMenu)
add_test(NAME ui.open_project COMMAND world_architect_project_menu_tests opensUnicodeProjectAndKeepsItOnFailure)
add_test(NAME ui.save_project COMMAND world_architect_project_menu_tests savesAndReopensRenamedProject)
add_test(NAME ui.unsaved_project COMMAND world_architect_project_menu_tests protectsUnsavedChanges)
set_tests_properties(ui.new_project ui.open_project ui.save_project ui.unsaved_project PROPERTIES
    TIMEOUT 20
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Widgets>"
    ENVIRONMENT "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Widgets>/../plugins/platforms"
)
