# Calibration Examples CMakeLists.txt

cmake_minimum_required(VERSION 3.27)

# Calibration Example
add_executable(calibration_example
    calibration_example.cpp
)

# Link with calibration and core libraries
target_link_libraries(calibration_example
    PRIVATE turbo_snail_calibration
    PRIVATE turbo_snail_core
)

# Include directories
target_include_directories(calibration_example
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# Apply common properties
set_target_properties(calibration_example PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

# Platform-specific compile definitions
target_compile_definitions(calibration_example PRIVATE
    $<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN;NOMINMAX;UNICODE;_UNICODE;_CRT_SECURE_NO_WARNINGS;_SILENCE_CXX17_C_HEADER_DEPRECATION_WARNING>
    $<$<PLATFORM_ID:Darwin>:GL_SILENCE_DEPRECATION>
    $<$<PLATFORM_ID:Linux>:LINUX;_LINUX_>
)

# Install example
install(TARGETS calibration_example
    RUNTIME DESTINATION bin/examples
)