add_library(world_architect_ui STATIC error_dialog.cpp error_dialog.h main_window.cpp main_window.h)
target_include_directories(world_architect_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(world_architect_ui PUBLIC Qt6::Widgets)
