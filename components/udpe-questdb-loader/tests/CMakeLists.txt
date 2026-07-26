cmake_minimum_required(VERSION 3.20)

# Find GoogleTest
find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.14.0
    )
    FetchContent_MakeAvailable(googletest)
endif()

# Find UDPE dependencies
find_package(udpe-core REQUIRED)

# Test executable
add_executable(test_questdb_loader
    test_questdb_loader.cpp
)

target_link_libraries(test_questdb_loader 
    PRIVATE 
    udpe::udpe-core
    udpe-questdb-loader  # Link to local target
    Threads::Threads
    gtest_main
    gtest
)

# Enable testing
enable_testing()

# Register test with CTest
add_test(NAME QuestDBLoaderTests COMMAND test_questdb_loader)

# Set test properties
set_tests_properties(QuestDBLoaderTests PROPERTIES
    TIMEOUT 30
    PASS_REGULAR_EXPRESSION "PASSED"
    LABELS "unit"
)