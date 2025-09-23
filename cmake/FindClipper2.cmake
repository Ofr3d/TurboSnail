# FindClipper2.cmake - Find Clipper2 library
#
# This module defines:
#   Clipper2_FOUND - True if Clipper2 was found
#   Clipper2_INCLUDE_DIRS - Include directories for Clipper2
#   Clipper2_LIBRARIES - Libraries to link against
#   Clipper2::clipper2 - Imported target for Clipper2

# Find include directory
find_path(Clipper2_INCLUDE_DIR
    NAMES clipper2/clipper.h
    PATHS ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/x64-windows/include
    NO_DEFAULT_PATH
)

# Find library
find_library(Clipper2_LIBRARY
    NAMES Clipper2
    PATHS ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/x64-windows/lib
    NO_DEFAULT_PATH
)

# Handle find_package arguments
include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Clipper2
    DEFAULT_MSG
    Clipper2_INCLUDE_DIR
    Clipper2_LIBRARY
)

# Set variables
if(Clipper2_FOUND)
    set(Clipper2_INCLUDE_DIRS ${Clipper2_INCLUDE_DIR})
    set(Clipper2_LIBRARIES ${Clipper2_LIBRARY})

    # Create imported target
    if(NOT TARGET Clipper2::clipper2)
        add_library(Clipper2::clipper2 UNKNOWN IMPORTED)
        set_target_properties(Clipper2::clipper2 PROPERTIES
            IMPORTED_LOCATION "${Clipper2_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${Clipper2_INCLUDE_DIR}"
        )
    endif()
endif()

mark_as_advanced(Clipper2_INCLUDE_DIR Clipper2_LIBRARY)