cmake_minimum_required(VERSION 3.20)
project(udpe-builder 
    VERSION 1.0.0
    DESCRIPTION "UDPE ETL Process Builder"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Dependencies
find_package(PkgConfig REQUIRED)

# yaml-cpp for configuration parsing
find_package(yaml-cpp QUIET)
if(NOT yaml-cpp_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        yaml-cpp
        GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
        GIT_TAG yaml-cpp-0.7.0
    )
    FetchContent_MakeAvailable(yaml-cpp)
endif()

# CLI argument parsing
find_package(cxxopts QUIET)
if(NOT cxxopts_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        cxxopts
        GIT_REPOSITORY https://github.com/jarro2783/cxxopts.git
        GIT_TAG v3.1.1
    )
    FetchContent_MakeAvailable(cxxopts)
endif()

# UDPE Builder executable
add_executable(udpe-builder
    src/main.cpp
    src/config_parser.cpp
    src/cmake_generator.cpp
    src/main_generator.cpp
    src/docker_generator.cpp
)

target_include_directories(udpe-builder PRIVATE include)

target_link_libraries(udpe-builder PRIVATE
    yaml-cpp
    cxxopts
)

# Install
install(TARGETS udpe-builder
    RUNTIME DESTINATION bin
)

install(DIRECTORY example-configs/
    DESTINATION share/udpe-builder/examples
)

install(DIRECTORY templates/
    DESTINATION share/udpe-builder/templates
)