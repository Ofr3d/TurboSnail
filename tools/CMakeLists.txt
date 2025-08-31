# Tools CMakeLists.txt

# Mesh validation tool
add_executable(mesh_validator
    mesh_validator/main.cpp
)

target_link_libraries(mesh_validator
    mako_core
    mako_utils
)

# Benchmark runner
add_executable(benchmark_runner
    benchmark_runner/main.cpp
)

target_link_libraries(benchmark_runner
    mako_core
    mako_utils
    mako_algorithms
)

# Install tools
install(TARGETS mesh_validator benchmark_runner
    RUNTIME DESTINATION bin/tools
)