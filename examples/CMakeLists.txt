# Examples and plugins directory

# For in-tree builds, we can access axon directly
# For out-of-tree builds, users would need to find_package(axon REQUIRED)
if(TARGET axon::axon)
    # We're building in-tree, axon is already available
else()
    # Try to find axon package for out-of-tree builds
    find_package(axon REQUIRED)
endif()

# Include the plugin helper macros
# For in-tree: use relative path to cmake directory
# For out-of-tree: use the installed location
if(NOT AxonPlugin_INCLUDED)
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../cmake")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/AxonPlugin.cmake")
        include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/AxonPlugin.cmake)
    else()
        list(APPEND CMAKE_MODULE_PATH "${axon_DIR}")
        include(AxonPlugin)
    endif()
endif()

# Build the echo plugin example (non-templated Task)
axon_add_plugin(echo_plugin
    SOURCES echo_plugin.cpp
)

# Build the sensor plugin example (templated Task<SensorReading>)
axon_add_plugin(sensor_plugin
    SOURCES sensor_plugin.cpp
)

# Install plugins
axon_install_plugin(echo_plugin DESTINATION lib/axon/plugins)
axon_install_plugin(sensor_plugin DESTINATION lib/axon/plugins)

# Build the plugin loader example executable (non-templated)
add_executable(load_plugin_example load_plugin_example.cpp)
target_link_libraries(load_plugin_example PRIVATE axon::axon)
target_compile_options(load_plugin_example PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

# Build the typed plugin loader example executable (templated)
add_executable(load_typed_plugin_example load_typed_plugin_example.cpp)
target_link_libraries(load_typed_plugin_example PRIVATE axon::axon)
target_compile_options(load_typed_plugin_example PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

# Build the plugin metadata loader example (with metadata queries)
add_executable(plugin_with_metadata_loader plugin_with_metadata_loader.cpp)
target_link_libraries(plugin_with_metadata_loader PRIVATE axon::axon)
target_compile_options(plugin_with_metadata_loader PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
