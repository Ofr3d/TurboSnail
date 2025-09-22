#pragma once

#include "../engine/mesh.hpp"
#include "../engine/types.hpp"

// MINIMAL 3D VIEWER - Single responsibility: render meshes to screen
namespace turbo_snail {
namespace render {

class Viewer {
public:
    // SMART: One clear interface for rendering
    static void render_mesh(
        const Mesh& mesh, 
        const ViewConfig& config,
        float screen_width, 
        float screen_height
    );
    
private:
    // MODULAR: Each projection type separate
    struct Point2D { float x, y; };
    static Point2D project_isometric(const Point3D& point, float scale);
    static void draw_triangle(const Point2D& p1, const Point2D& p2, const Point2D& p3, const Color& color);
    static void draw_wireframe(const Point2D& p1, const Point2D& p2, const Point2D& p3, const Color& color);
};

} // namespace render
} // namespace turbo_snail