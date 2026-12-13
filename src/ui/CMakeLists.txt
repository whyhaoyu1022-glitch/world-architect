add_library(world_architect_ui STATIC
    error_dialog.cpp error_dialog.h main_window.cpp main_window.h map_canvas.cpp map_canvas.h
    task_panel.cpp task_panel.h
    project_dialogs.cpp project_dialogs.h
)
set_target_properties(world_architect_ui PROPERTIES AUTOMOC ON)
target_include_directories(world_architect_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(world_architect_ui PUBLIC Qt6::Widgets world_architect_geo world_architect_rendering PRIVATE world_architect_map_view)

target_sources(world_architect_ui PRIVATE dem_preview_dialog.cpp dem_preview_dialog.h)
