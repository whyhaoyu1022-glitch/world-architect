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

add_executable(world_architect_geo_tests geographic_coordinate_test.cpp)
target_link_libraries(world_architect_geo_tests PRIVATE world_architect_geo Catch2::Catch2WithMain)

target_sources(world_architect_geo_tests PRIVATE map_projection_test.cpp)
add_test(NAME unit.equirectangular_forward COMMAND world_architect_geo_tests "[eqc-forward]")
set_tests_properties(unit.equirectangular_forward PROPERTIES TIMEOUT 15)
add_test(NAME unit.equirectangular_inverse COMMAND world_architect_geo_tests "[eqc-inverse]")
set_tests_properties(unit.equirectangular_inverse PROPERTIES TIMEOUT 15)
add_test(NAME unit.web_mercator_domain COMMAND world_architect_geo_tests "[web-mercator]")
set_tests_properties(unit.web_mercator_domain PROPERTIES TIMEOUT 15)

add_test(NAME unit.longitude_normalization COMMAND world_architect_geo_tests "[longitude]")
set_tests_properties(unit.longitude_normalization PROPERTIES TIMEOUT 15)
add_test(NAME unit.latitude_validation COMMAND world_architect_geo_tests "[latitude]")
set_tests_properties(unit.latitude_validation PROPERTIES TIMEOUT 15)
add_test(NAME unit.geographic_coordinate COMMAND world_architect_geo_tests "[coordinate]")
set_tests_properties(unit.geographic_coordinate PROPERTIES TIMEOUT 15)

add_executable(world_architect_brush_tests brush_footprint_test.cpp)
target_link_libraries(world_architect_brush_tests PRIVATE world_architect_raster Catch2::Catch2WithMain)
add_test(NAME unit.brush_footprint COMMAND world_architect_brush_tests "[brush-footprint]")
add_test(NAME unit.brush_falloff COMMAND world_architect_brush_tests "[brush-falloff]")
set_tests_properties(unit.brush_footprint unit.brush_falloff PROPERTIES TIMEOUT 20)

add_executable(world_architect_raster_grid_tests raster_grid_test.cpp)
target_link_libraries(world_architect_raster_grid_tests PRIVATE world_architect_raster Catch2::Catch2WithMain)
add_test(NAME unit.raster_grid_lookup COMMAND world_architect_raster_grid_tests "[raster-grid]")
set_tests_properties(unit.raster_grid_lookup PROPERTIES TIMEOUT 20)
add_test(NAME unit.raster_tile_index COMMAND world_architect_raster_grid_tests "[raster-tiles]")
set_tests_properties(unit.raster_tile_index PROPERTIES TIMEOUT 20)

add_executable(world_architect_elevation_sampling_tests elevation_sampling_test.cpp)
target_link_libraries(world_architect_elevation_sampling_tests PRIVATE world_architect_raster Catch2::Catch2WithMain)
add_test(NAME unit.raster_nearest_sample COMMAND world_architect_elevation_sampling_tests "[elevation-nearest]")
set_tests_properties(unit.raster_nearest_sample PROPERTIES TIMEOUT 20)
add_test(NAME unit.raster_bilinear_sample COMMAND world_architect_elevation_sampling_tests "[elevation-bilinear]")
set_tests_properties(unit.raster_bilinear_sample PROPERTIES TIMEOUT 20)
add_test(NAME unit.raster_cross_tile_sample COMMAND world_architect_elevation_sampling_tests "[elevation-cross-tile]")
set_tests_properties(unit.raster_cross_tile_sample PROPERTIES TIMEOUT 20)

target_sources(world_architect_elevation_sampling_tests PRIVATE elevation_layers_test.cpp)
add_test(NAME unit.raster_layer_priority COMMAND world_architect_elevation_sampling_tests "[elevation-layer-priority]")
set_tests_properties(unit.raster_layer_priority PROPERTIES TIMEOUT 20)
add_test(NAME unit.raster_query_details COMMAND world_architect_elevation_sampling_tests "[elevation-query-details]")
set_tests_properties(unit.raster_query_details PROPERTIES TIMEOUT 20)

add_test(NAME unit.raster_viewport_tiles COMMAND world_architect_raster_grid_tests "[raster-viewport]")
set_tests_properties(unit.raster_viewport_tiles PROPERTIES TIMEOUT 20)
target_sources(world_architect_raster_grid_tests PRIVATE raster_tile_cache_test.cpp)
add_test(NAME unit.raster_tile_cache COMMAND world_architect_raster_grid_tests "[raster-tile-cache]")
set_tests_properties(unit.raster_tile_cache PROPERTIES TIMEOUT 20)
target_sources(world_architect_raster_grid_tests PRIVATE raster_overview_test.cpp)
add_test(NAME unit.raster_display_overview COMMAND world_architect_raster_grid_tests "[raster-overview]")
set_tests_properties(unit.raster_display_overview PROPERTIES TIMEOUT 20)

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

target_sources(world_architect_brush_tests PRIVATE elevation_brush_test.cpp)
add_test(NAME unit.brush_raise COMMAND world_architect_brush_tests "[brush-raise]")
set_tests_properties(unit.brush_raise PROPERTIES TIMEOUT 20)
add_test(NAME unit.brush_lower COMMAND world_architect_brush_tests "[brush-lower]")
set_tests_properties(unit.brush_lower PROPERTIES TIMEOUT 20)
add_test(NAME unit.brush_flatten COMMAND world_architect_brush_tests "[brush-flatten]")
set_tests_properties(unit.brush_flatten PROPERTIES TIMEOUT 20)
add_test(NAME unit.brush_smooth COMMAND world_architect_brush_tests "[brush-smooth]")
set_tests_properties(unit.brush_smooth PROPERTIES TIMEOUT 20)

add_executable(world_architect_terrain_tests terrain_editor_test.cpp)
target_link_libraries(world_architect_terrain_tests PRIVATE world_architect_terrain_editor Catch2::Catch2WithMain)
add_test(NAME unit.brush_preview COMMAND world_architect_terrain_tests "[brush-preview]")
set_tests_properties(unit.brush_preview PROPERTIES TIMEOUT 20)
add_test(NAME unit.brush_stroke COMMAND world_architect_terrain_tests "[brush-stroke]")
set_tests_properties(unit.brush_stroke PROPERTIES TIMEOUT 20)
add_test(NAME unit.brush_redo COMMAND world_architect_terrain_tests "[brush-redo]")
set_tests_properties(unit.brush_redo PROPERTIES TIMEOUT 20)
add_test(NAME unit.brush_fork COMMAND world_architect_terrain_tests "[brush-fork]")
set_tests_properties(unit.brush_fork PROPERTIES TIMEOUT 20)

add_executable(world_architect_measurement_tests geodesic_measure_test.cpp)
target_link_libraries(world_architect_measurement_tests PRIVATE world_architect_measurements Catch2::Catch2WithMain)
add_test(NAME unit.geodesic_length COMMAND world_architect_measurement_tests "[geodesic-length]")
set_tests_properties(unit.geodesic_length PROPERTIES
    TIMEOUT 15
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
)
add_test(NAME unit.geodesic_area COMMAND world_architect_measurement_tests "[geodesic-area]")
set_tests_properties(unit.geodesic_area PROPERTIES
    TIMEOUT 15
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
)

add_executable(world_architect_derivative_tests terrain_derivatives_test.cpp)
target_link_libraries(world_architect_derivative_tests PRIVATE world_architect_terrain_analysis Catch2::Catch2WithMain)
add_test(NAME unit.terrain_slope COMMAND world_architect_derivative_tests "[terrain-slope]")
set_tests_properties(unit.terrain_slope PROPERTIES TIMEOUT 20)
add_test(NAME unit.terrain_aspect COMMAND world_architect_derivative_tests "[terrain-aspect]")
set_tests_properties(unit.terrain_aspect PROPERTIES TIMEOUT 20)

target_sources(world_architect_derivative_tests PRIVATE coastline_test.cpp)
add_test(NAME unit.coastline COMMAND world_architect_derivative_tests "[coastline]")
set_tests_properties(unit.coastline PROPERTIES TIMEOUT 20)
