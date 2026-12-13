add_library(world_architect_app STATIC application.cpp application.h project_menu.cpp project_menu.h)
target_include_directories(world_architect_app PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(world_architect_app PUBLIC world_architect_logging
    PRIVATE world_architect_ui world_architect_project_session)

qt_add_executable(world_architect WIN32 main.cpp)
target_link_libraries(world_architect PRIVATE world_architect_app Qt6::Widgets)
set_target_properties(world_architect PROPERTIES OUTPUT_NAME WorldArchitect)

target_sources(world_architect_app PRIVATE dem_import_menu.cpp dem_import_menu.h)
target_link_libraries(world_architect_app PRIVATE world_architect_import_export)
add_dependencies(world_architect world_architect_proj_assets)
add_custom_command(TARGET world_architect POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${WORLD_ARCHITECT_PROJ_STAGE}/share/proj"
        "$<TARGET_FILE_DIR:world_architect>/share/proj"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/gdal"
        "$<TARGET_FILE_DIR:world_architect>/share/gdal"
    VERBATIM
)
