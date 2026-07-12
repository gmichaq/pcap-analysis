cmake_minimum_required(VERSION 3.16)

project(traffic_analyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler warnings
add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
)

# Release flags
set(CMAKE_CXX_FLAGS_RELEASE "-O2")

# Automatically collect source files
file(GLOB_RECURSE SOURCES
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
)

add_executable(traffic_analyzer ${SOURCES})

target_include_directories(traffic_analyzer PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)
