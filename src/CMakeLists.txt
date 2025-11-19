# Collect all source files
file(GLOB_RECURSE AXON_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

# Collect all header files
file(GLOB_RECURSE AXON_HEADERS
    "${PROJECT_SOURCE_DIR}/include/axon/*.hpp"
)

# Create library target
add_library(axon ${AXON_SOURCES} ${AXON_HEADERS})
add_library(axon::axon ALIAS axon)

# Set target properties
target_include_directories(axon
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# Compiler flags for real-time performance
target_compile_options(axon PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -O3
)

# Link libraries (add as needed, e.g., pthread for real-time apps)
find_package(Threads REQUIRED)
target_link_libraries(axon PUBLIC Threads::Threads)

# Link against dl for dynamic loading support
target_link_libraries(axon PRIVATE dl)

# Installation
install(TARGETS axon
    EXPORT axonTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
