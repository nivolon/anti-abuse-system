cmake_minimum_required(VERSION 3.20)
project(udpe-core 
    VERSION 1.0.0 
    DESCRIPTION "Unified Data Processing Engine - Core Framework"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Export compile commands for IDEs
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Core library - header only
add_library(udpe-core INTERFACE)
add_library(udpe::core ALIAS udpe-core)

target_include_directories(udpe-core INTERFACE 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(udpe-core INTERFACE cxx_std_20)

# Tests
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    option(BUILD_TESTING "Build tests" ON)
else()
    option(BUILD_TESTING "Build tests" OFF)
endif()

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

# Installation
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS udpe-core
    EXPORT udpe-core-targets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.hpp"
)

# Generate and install package config files
configure_package_config_file(
    cmake/udpe-core-config.cmake.in
    udpe-core-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/udpe-core
)

write_basic_package_version_file(
    udpe-core-config-version.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(EXPORT udpe-core-targets
    FILE udpe-core-targets.cmake
    NAMESPACE udpe::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/udpe-core
)

install(FILES 
    "${CMAKE_CURRENT_BINARY_DIR}/udpe-core-config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/udpe-core-config-version.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/udpe-core
)