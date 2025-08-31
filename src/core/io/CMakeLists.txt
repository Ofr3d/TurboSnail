# I/O library CMakeLists.txt

add_library(mako_io STATIC
    file_reader.cpp
    gcode_writer.cpp
    metadata_cache.cpp
)

target_include_directories(mako_io
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_features(mako_io PUBLIC cxx_std_17)

# Link with geometry and utils
target_link_libraries(mako_io
    PUBLIC
        mako_geometry
        mako_utils
)