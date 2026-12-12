add_library(world_architect_app STATIC application.cpp application.h project_menu.cpp project_menu.h)
target_include_directories(world_architect_app PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(world_architect_app PUBLIC world_architect_logging
    PRIVATE world_architect_ui world_architect_project_session)

qt_add_executable(world_architect WIN32 main.cpp)
target_link_libraries(world_architect PRIVATE world_architect_app Qt6::Widgets)
set_target_properties(world_architect PROPERTIES OUTPUT_NAME WorldArchitect)
