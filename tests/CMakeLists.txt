# Fetch GoogleTest
include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
)

# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

# Enable testing
enable_testing()

# Collect test files
file(GLOB_RECURSE TEST_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

# Create test executable
if(TEST_SOURCES)
    add_executable(axon_tests ${TEST_SOURCES})

    target_link_libraries(axon_tests
        PRIVATE
        axon::axon
        GTest::gtest_main
    )

    target_compile_options(axon_tests PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    # Discover tests
    include(GoogleTest)
    gtest_discover_tests(axon_tests)
else()
    message(STATUS "No test files found in tests/")
endif()
