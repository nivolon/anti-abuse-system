cmake_minimum_required(VERSION 3.20)
project(mt4_extractor VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)

# Find Unix ODBC
pkg_check_modules(ODBC REQUIRED odbc)
if(NOT ODBC_FOUND)
    find_path(ODBC_INCLUDE_DIR sql.h PATHS /usr/include /usr/local/include)
    find_library(ODBC_LIBRARY odbc PATHS /usr/lib /usr/local/lib)
    
    if(NOT ODBC_INCLUDE_DIR OR NOT ODBC_LIBRARY)
        message(FATAL_ERROR "ODBC not found. Install unixodbc-dev")
    endif()
    
    set(ODBC_INCLUDE_DIRS ${ODBC_INCLUDE_DIR})
    set(ODBC_LIBRARIES ${ODBC_LIBRARY})
endif()

# MT4 Extractor library
add_library(mt4_extractor
    src/mt4_extractor.cpp
    include/trade_data.hpp
    include/mt4_extractor.hpp
)

target_include_directories(mt4_extractor PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
    ${ODBC_INCLUDE_DIRS}
)

target_link_directories(mt4_extractor PUBLIC
    ${ODBC_LIBRARY_DIRS}
)

target_link_libraries(mt4_extractor PUBLIC
    ${ODBC_LIBRARIES}
)

target_compile_definitions(mt4_extractor PRIVATE
    ${ODBC_CFLAGS_OTHER}
)

# Enable testing if this is the main project
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    enable_testing()
    add_subdirectory(tests)
endif()

# Installation
install(TARGETS mt4_extractor
    EXPORT mt4_extractor-targets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.hpp"
)

install(EXPORT mt4_extractor-targets
    FILE mt4_extractor-config.cmake
    NAMESPACE udpe::
    DESTINATION lib/cmake/mt4_extractor
)