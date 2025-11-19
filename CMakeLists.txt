cmake_minimum_required(VERSION 3.25)

project(axon
    VERSION 0.1.0
    DESCRIPTION "A C++23 library for real-time data processing and acquisition"
    LANGUAGES CXX
)

# Set C++23 standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Options
option(AXON_BUILD_TESTS "Build tests" ON)
option(AXON_BUILD_EXAMPLES "Build examples" OFF)
option(AXON_BUILD_DOCS "Build documentation with Doxygen" OFF)

# Include CMake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# Export compile commands for IDE support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Doxygen for documentation (optional)
if(AXON_BUILD_DOCS)
    # Find doxygen executable (prefer system installation)
    find_package(Doxygen)

    if(DOXYGEN_FOUND)
        message(STATUS "Found Doxygen: ${DOXYGEN_EXECUTABLE}")
    else()
        message(WARNING "Doxygen not found. Install with: brew install doxygen")
        message(WARNING "Documentation generation will be disabled.")
        set(AXON_BUILD_DOCS OFF)
    endif()
endif()

# Library target
add_subdirectory(src)

# Tests
if(AXON_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Examples
if(AXON_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# Installation
include(GNUInstallDirs)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT axonTargets
    FILE axonTargets.cmake
    NAMESPACE axon::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/axon
)

# Generate package config files
include(CMakePackageConfigHelpers)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/axonConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/axonConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/axon
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/axonConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/axonConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/axonConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/axon
)

# Install CMake helper modules
install(FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/AxonPlugin.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/axon
)

# Documentation target
if(AXON_BUILD_DOCS)
    # Generate Doxyfile from template
    set(DOXYGEN_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/docs")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in"
        "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
        @ONLY
    )

    # Create custom target for documentation
    add_custom_target(docs
        COMMAND doxygen "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        COMMENT "Generating API documentation with Doxygen..."
        VERBATIM
    )

    # Make docs depend on doxygen being available
    if(TARGET doxygen)
        add_dependencies(docs doxygen)
    endif()

    # Installation for documentation
    install(DIRECTORY "${DOXYGEN_OUTPUT_DIR}/html"
        DESTINATION "${CMAKE_INSTALL_DOCDIR}"
        OPTIONAL
    )

    message(STATUS "Documentation target 'docs' added. Run 'cmake --build . --target docs' to generate.")
endif()
