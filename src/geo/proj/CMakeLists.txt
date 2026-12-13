find_package(PROJ 9.6.2 EXACT CONFIG REQUIRED)
find_package(liblzma CONFIG REQUIRED)
find_package(libjpeg-turbo CONFIG REQUIRED)

add_library(world_architect_proj STATIC
    proj_runtime.cpp proj_runtime.h proj_context.h
    project_crs.cpp project_crs.h
)
target_include_directories(world_architect_proj PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(world_architect_proj PUBLIC world_architect_domain world_architect_geo PRIVATE PROJ::proj)

set(WORLD_ARCHITECT_PROJ_STAGE "${CMAKE_BINARY_DIR}/proj-runtime/$<CONFIG>")
set(WORLD_ARCHITECT_PROJ_STAGE "${WORLD_ARCHITECT_PROJ_STAGE}" PARENT_SCOPE)
set(proj_package "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share")

add_custom_target(world_architect_proj_assets ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "${WORLD_ARCHITECT_PROJ_STAGE}/share/proj" "${WORLD_ARCHITECT_PROJ_STAGE}/licenses"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:PROJ::proj>" "$<TARGET_FILE:unofficial::sqlite3::sqlite3>"
        "$<TARGET_FILE:liblzma::liblzma>" "$<TARGET_FILE:libjpeg-turbo::jpeg>"
        "$<TARGET_FILE_DIR:PROJ::proj>/tiff$<$<CONFIG:Debug>:d>.dll"
        "$<TARGET_FILE_DIR:PROJ::proj>/zlib$<$<CONFIG:Debug>:d>1.dll"
        "${WORLD_ARCHITECT_PROJ_STAGE}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${proj_package}/proj/proj.db" "${proj_package}/proj/proj.ini"
        "${WORLD_ARCHITECT_PROJ_STAGE}/share/proj"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${proj_package}/proj/copyright" "${WORLD_ARCHITECT_PROJ_STAGE}/licenses/PROJ.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${proj_package}/sqlite3/copyright" "${WORLD_ARCHITECT_PROJ_STAGE}/licenses/SQLite.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${proj_package}/nlohmann-json/copyright" "${WORLD_ARCHITECT_PROJ_STAGE}/licenses/nlohmann-json.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${proj_package}/tiff/copyright" "${WORLD_ARCHITECT_PROJ_STAGE}/licenses/TIFF.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${proj_package}/liblzma/copyright" "${WORLD_ARCHITECT_PROJ_STAGE}/licenses/liblzma.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${proj_package}/zlib/copyright" "${WORLD_ARCHITECT_PROJ_STAGE}/licenses/zlib.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${proj_package}/libjpeg-turbo/copyright" "${WORLD_ARCHITECT_PROJ_STAGE}/licenses/libjpeg-turbo.txt"
    VERBATIM
)
