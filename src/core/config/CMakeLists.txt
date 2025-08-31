# Config library CMakeLists.txt

add_library(mako_config STATIC
    print_config.cpp
    printer_profile.cpp
    material_profile.cpp
)

target_include_directories(mako_config
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_features(mako_config PUBLIC cxx_std_17)

# Link with utils
target_link_libraries(mako_config
    PUBLIC
        mako_utils
)