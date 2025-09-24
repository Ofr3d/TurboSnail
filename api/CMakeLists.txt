cmake_minimum_required(VERSION 3.27)
project(TurboSnailMobileAPI VERSION 1.0.0 LANGUAGES CXX DESCRIPTION "Mobile API for TurboSnail")

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type configurations
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Windows-specific configuration
if(WIN32)
    set(VCPKG_TRIPLET "x64-windows")
    add_definitions(-DWIN32_LEAN_AND_MEAN -DNOMINMAX -DUNICODE -D_UNICODE -D_CRT_SECURE_NO_WARNINGS)
    add_definitions(-D_SILENCE_CXX17_C_HEADER_DEPRECATION_WARNING)
    add_definitions(-D_WIN32_WINNT=0x0601)
endif()

# Manual vcpkg integration
set(VCPKG_INSTALLED "${CMAKE_CURRENT_SOURCE_DIR}/../vcpkg/installed/${VCPKG_TRIPLET}")
set(VCPKG_INCLUDE_DIRS "${VCPKG_INSTALLED}/include")
set(VCPKG_LIB_DIRS "${VCPKG_INSTALLED}/lib")

# Add include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${VCPKG_INCLUDE_DIRS})
link_directories(${VCPKG_LIB_DIRS})

# Find required packages
find_package(Threads REQUIRED)

# Define mobile API sources
set(TURBOSNAIL_MOBILE_API_SOURCES
    rest_api_framework.cpp
    realtime_sync.cpp
    mobile_endpoints.cpp
    push_notifications.cpp
    ../interop/websocket_server.cpp
)

# Create mobile API library
add_library(turbo_snail_mobile_api STATIC ${TURBOSNAIL_MOBILE_API_SOURCES})

# Link libraries
target_link_libraries(turbo_snail_mobile_api
    # System libraries
    Threads::Threads

    # vcpkg libraries (these might not be available, so we'll make them optional)
    $<$<BOOL:${VCPKG_INSTALLED}>:optimized spdlog.lib debug spdlogd.lib>
    $<$<BOOL:${VCPKG_INSTALLED}>:optimized fmt.lib debug fmtd.lib>
    $<$<BOOL:${VCPKG_INSTALLED}>:optimized nlohmann_json.lib debug nlohmann_json.lib>
    $<$<BOOL:${VCPKG_INSTALLED}>:optimized boost_system-vc143-mt-x64-1_88.lib debug boost_system-vc143-mt-gd-x64-1_88.lib>
    $<$<BOOL:${VCPKG_INSTALLED}>:optimized boost_filesystem-vc143-mt-x64-1_88.lib debug boost_filesystem-vc143-mt-gd-x64-1_88.lib>
)

# Add include directories for the target
target_include_directories(turbo_snail_mobile_api
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${VCPKG_INCLUDE_DIRS}
)

# Set compile features
target_compile_features(turbo_snail_mobile_api PRIVATE cxx_std_17)

# Create standalone test executable
add_executable(turbo_snail_mobile_api_standalone_test standalone_api_test.cpp)

# Link the mobile API library to the test
target_link_libraries(turbo_snail_mobile_api_standalone_test
    turbo_snail_mobile_api
)

# Add include directories for the test
target_include_directories(turbo_snail_mobile_api_standalone_test
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${VCPKG_INCLUDE_DIRS}
)

# Set compile features for the test
target_compile_features(turbo_snail_mobile_api_standalone_test PRIVATE cxx_std_17)

# Add WebSocket++ definitions if available
target_compile_definitions(turbo_snail_mobile_api_standalone_test
    PRIVATE $<$<PLATFORM_ID:Windows>:_WIN32_WINNT=0x0601>
)

# Install rules
install(TARGETS turbo_snail_mobile_api turbo_snail_mobile_api_standalone_test
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)