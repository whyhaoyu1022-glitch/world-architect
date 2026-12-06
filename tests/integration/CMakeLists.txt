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
