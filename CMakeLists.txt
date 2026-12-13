cmake_minimum_required(VERSION 3.27)

project(WorldArchitect LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "World Architect requires a 64-bit Windows build with MSVC. Use the windows-x64 preset.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(/W4 /permissive- /utf-8 /Zc:__cplusplus)

find_package(Qt6 6.8.3 EXACT CONFIG REQUIRED COMPONENTS Widgets)
find_package(spdlog 1.15.3 EXACT CONFIG REQUIRED)
find_package(fmt 11.0.2 EXACT CONFIG REQUIRED)

message(STATUS "World Architect toolchain: ${CMAKE_GENERATOR}, ${CMAKE_GENERATOR_PLATFORM}, "
               "${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}, C++${CMAKE_CXX_STANDARD}, Qt ${Qt6_VERSION}")
message(STATUS "World Architect logging: spdlog ${spdlog_VERSION}, fmt ${fmt_VERSION}")

add_subdirectory(src/infrastructure/logging)
add_subdirectory(src/rendering)
add_subdirectory(src/domain)
add_subdirectory(src/geo)
add_subdirectory(src/geo/proj)
add_subdirectory(src/vector)
add_subdirectory(src/storage)
add_subdirectory(src/raster)
add_subdirectory(src/geo_analysis)
add_subdirectory(src/geo/view)
add_subdirectory(src/application)
add_subdirectory(src/ui)
add_subdirectory(src/import_export)
add_subdirectory(src/app)

include(CTest)
if(BUILD_TESTING)
    find_package(Catch2 3.8.1 EXACT CONFIG REQUIRED)
    find_package(Qt6 ${Qt6_VERSION} EXACT CONFIG REQUIRED COMPONENTS Test)
    message(STATUS "World Architect test framework: Catch2 ${Catch2_VERSION} and Qt Test ${Qt6Test_VERSION}")

    add_subdirectory(tests/unit)
    add_subdirectory(tests/ui)
    add_subdirectory(tests/integration)
endif()
