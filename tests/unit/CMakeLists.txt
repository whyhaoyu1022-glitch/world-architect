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

add_test(NAME unit.longitude_normalization COMMAND world_architect_geo_tests "[longitude]")
set_tests_properties(unit.longitude_normalization PROPERTIES TIMEOUT 15)
add_test(NAME unit.latitude_validation COMMAND world_architect_geo_tests "[latitude]")
set_tests_properties(unit.latitude_validation PROPERTIES TIMEOUT 15)
add_test(NAME unit.geographic_coordinate COMMAND world_architect_geo_tests "[coordinate]")
set_tests_properties(unit.geographic_coordinate PROPERTIES TIMEOUT 15)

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
