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

add_executable(mt4_extractor_tests
    mt4_extractor_tests.cpp
)

target_link_libraries(mt4_extractor_tests
    mt4_extractor
    gtest_main
    gmock_main
)

include(GoogleTest)
gtest_discover_tests(mt4_extractor_tests)