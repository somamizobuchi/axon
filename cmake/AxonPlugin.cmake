# AxonPlugin.cmake
# CMake helper functions for building axon plugins
#
# This module provides helper functions to simplify plugin development.
# Include it in your plugin's CMakeLists.txt:
#
#   find_package(axon REQUIRED)
#   include(${axon_DIR}/AxonPlugin.cmake)
#
# Then use the helper function:
#
#   axon_add_plugin(my_plugin
#       SOURCES my_plugin.cpp
#       LIBRARIES my_custom_lib
#   )

# Ensure axon is available (either in-tree or installed)
if(NOT axon_FOUND AND NOT TARGET axon::axon)
    message(FATAL_ERROR "axon must be found before using AxonPlugin module")
endif()

set(AxonPlugin_INCLUDED TRUE)

##
# Add a plugin target
#
# axon_add_plugin(name
#     [SOURCES source1.cpp source2.cpp ...]
#     [HEADERS header1.hpp header2.hpp ...]
#     [LIBRARIES lib1 lib2 ...]
#     [COMPILE_OPTIONS opt1 opt2 ...]
#     [OUTPUT_DIR directory]
# )
#
# Arguments:
#   name - Name of the plugin (without lib prefix or .so extension)
#   SOURCES - List of source files to compile
#   HEADERS - List of header files (for dependency tracking)
#   LIBRARIES - Additional libraries to link against
#   COMPILE_OPTIONS - Additional compiler flags
#   OUTPUT_DIR - Output directory for the .so file (default: lib)
#
function(axon_add_plugin PLUGIN_NAME)
    # Parse arguments
    set(options)
    set(oneValueArgs OUTPUT_DIR)
    set(multiValueArgs SOURCES HEADERS LIBRARIES COMPILE_OPTIONS)
    cmake_parse_arguments(PLUGIN "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    # Validate required arguments
    if(NOT PLUGIN_SOURCES)
        message(FATAL_ERROR "axon_add_plugin: SOURCES must be provided")
    endif()

    # Set default output directory
    if(NOT PLUGIN_OUTPUT_DIR)
        set(PLUGIN_OUTPUT_DIR "lib")
    endif()

    # Create the plugin target
    add_library(${PLUGIN_NAME} SHARED ${PLUGIN_SOURCES} ${PLUGIN_HEADERS})

    # Set target properties
    set_target_properties(${PLUGIN_NAME} PROPERTIES
        PREFIX "lib"
        SUFFIX ".so"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${PLUGIN_OUTPUT_DIR}"
        VERSION 1.0
        SOVERSION 1
    )

    # Link against axon
    target_link_libraries(${PLUGIN_NAME} PRIVATE axon::axon)

    # Link additional libraries if provided
    if(PLUGIN_LIBRARIES)
        target_link_libraries(${PLUGIN_NAME} PRIVATE ${PLUGIN_LIBRARIES})
    endif()

    # Add compiler options
    target_compile_options(${PLUGIN_NAME} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -fPIC
    )

    if(PLUGIN_COMPILE_OPTIONS)
        target_compile_options(${PLUGIN_NAME} PRIVATE ${PLUGIN_COMPILE_OPTIONS})
    endif()

    # Export target for installation
    set(${PLUGIN_NAME}_TARGET ${PLUGIN_NAME} PARENT_SCOPE)

endfunction()

##
# Install a plugin to the system
#
# axon_install_plugin(plugin_target [DESTINATION directory])
#
# Arguments:
#   plugin_target - Name of the plugin target created with axon_add_plugin
#   DESTINATION - Installation directory (default: lib/axon/plugins)
#
function(axon_install_plugin PLUGIN_TARGET)
    set(options)
    set(oneValueArgs DESTINATION)
    set(multiValueArgs)
    cmake_parse_arguments(INSTALL "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(NOT INSTALL_DESTINATION)
        set(INSTALL_DESTINATION "lib/axon/plugins")
    endif()

    install(TARGETS ${PLUGIN_TARGET}
        LIBRARY DESTINATION ${INSTALL_DESTINATION}
    )
endfunction()
