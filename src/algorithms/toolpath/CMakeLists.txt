# Toolpath optimization CMakeLists.txt

add_library(mako_toolpath STATIC
    tsinghua_pathfinder.cpp
    segment_chainer.cpp
    crossing_optimizer.cpp
)

target_include_directories(mako_toolpath
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

target_compile_features(mako_toolpath PUBLIC cxx_std_17)

target_link_libraries(mako_toolpath
    PUBLIC
        mako_core
        mako_utils
)