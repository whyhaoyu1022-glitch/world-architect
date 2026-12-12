add_executable(world_architect_unit_tests build_contract_test.cpp)
target_link_libraries(world_architect_unit_tests PRIVATE Catch2::Catch2WithMain)

add_test(NAME unit.build_contract COMMAND world_architect_unit_tests)
set_tests_properties(unit.build_contract PROPERTIES TIMEOUT 15)

add_executable(world_architect_domain_tests planet_definition_test.cpp)
target_link_libraries(world_architect_domain_tests PRIVATE world_architect_domain Catch2::Catch2WithMain)

add_test(NAME unit.planet_definition COMMAND world_architect_domain_tests)
set_tests_properties(unit.planet_definition PROPERTIES
    TIMEOUT 15
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
)

add_executable(world_architect_elevation_render_tests elevation_grayscale_test.cpp)
target_link_libraries(world_architect_elevation_render_tests PRIVATE world_architect_rendering Catch2::Catch2WithMain)
add_test(NAME unit.raster_elevation_grayscale COMMAND world_architect_elevation_render_tests "[elevation-grayscale]")
set_tests_properties(unit.raster_elevation_grayscale PROPERTIES
    TIMEOUT 20
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Gui>"
)

target_sources(world_architect_elevation_render_tests PRIVATE elevation_layer_view_test.cpp)
add_test(NAME unit.raster_layer_visibility COMMAND world_architect_elevation_render_tests "[elevation-layer-visibility]")
set_tests_properties(unit.raster_layer_visibility PROPERTIES
    TIMEOUT 20
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Gui>"
)

add_executable(world_architect_geo_tests geographic_coordinate_test.cpp)
target_link_libraries(world_architect_geo_tests PRIVATE world_architect_geo Catch2::Catch2WithMain)

add_test(NAME unit.longitude_normalization COMMAND world_architect_geo_tests "[longitude]")
set_tests_properties(unit.longitude_normalization PROPERTIES TIMEOUT 15)
add_test(NAME unit.latitude_validation COMMAND world_architect_geo_tests "[latitude]")
set_tests_properties(unit.latitude_validation PROPERTIES TIMEOUT 15)
add_test(NAME unit.geographic_coordinate COMMAND world_architect_geo_tests "[coordinate]")
set_tests_properties(unit.geographic_coordinate PROPERTIES TIMEOUT 15)
