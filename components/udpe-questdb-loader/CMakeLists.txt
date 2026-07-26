cmake_minimum_required(VERSION 3.20)
project(udpe-questdb-loader 
    VERSION 1.0.0
    DESCRIPTION "QuestDB Loader for UDPE"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Dependencies - udpe-core will be available as target

# Optional: Find networking library (for TCP connections)
find_package(Threads REQUIRED)

# QuestDB Loader header-only library
add_library(udpe-questdb-loader INTERFACE)
add_library(udpe::questdb-loader ALIAS udpe-questdb-loader)

target_include_directories(udpe-questdb-loader INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(udpe-questdb-loader INTERFACE
    Threads::Threads
)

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

install(TARGETS udpe-questdb-loader
    EXPORT udpe-questdb-loader-targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.hpp"
)

configure_package_config_file(
    cmake/udpe-questdb-loader-config.cmake.in
    udpe-questdb-loader-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/udpe-questdb-loader
)

write_basic_package_version_file(
    udpe-questdb-loader-config-version.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(EXPORT udpe-questdb-loader-targets
    FILE udpe-questdb-loader-targets.cmake
    NAMESPACE udpe::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/udpe-questdb-loader
)

install(FILES 
    "${CMAKE_CURRENT_BINARY_DIR}/udpe-questdb-loader-config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/udpe-questdb-loader-config-version.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/udpe-questdb-loader
)