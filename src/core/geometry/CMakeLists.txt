# Geometry library CMakeLists.txt

add_library(mako_geometry STATIC
    geometry_types.cpp
    mesh_analyzer_simple.cpp
    ray_caster.cpp
    manifold_utils.cpp
)

target_include_directories(mako_geometry
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_features(mako_geometry PUBLIC cxx_std_17)

# Add CGAL if available
if(CGAL_FOUND)
    target_link_libraries(mako_geometry PUBLIC CGAL::CGAL)
    target_compile_definitions(mako_geometry PUBLIC MAKO_HAS_CGAL)
endif()

# Add Embree if available
if(embree_FOUND)
    target_link_libraries(mako_geometry PUBLIC embree)
    target_compile_definitions(mako_geometry PUBLIC MAKO_HAS_EMBREE)
endif()