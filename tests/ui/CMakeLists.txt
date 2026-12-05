add_executable(world_architect_ui_tests main_window_test.cpp)
target_link_libraries(world_architect_ui_tests PRIVATE world_architect_ui Qt6::Test)
set_target_properties(world_architect_ui_tests PROPERTIES AUTOMOC ON)

add_test(NAME ui.main_window COMMAND world_architect_ui_tests)
set_tests_properties(ui.main_window PROPERTIES
    TIMEOUT 20
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Widgets>"
    ENVIRONMENT "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Widgets>/../plugins/platforms"
)
