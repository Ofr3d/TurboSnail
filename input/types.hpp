#pragma once

// MINIMAL CORE TYPES - Single source of truth for all basic types
namespace turbo_snail {

// Essential 3D types
struct Point3D {
    double x, y, z;
    Point3D(double x = 0, double y = 0, double z = 0) : x(x), y(y), z(z) {}
};

struct Triangle {
    Point3D v1, v2, v3;
    Triangle(const Point3D& a, const Point3D& b, const Point3D& c) : v1(a), v2(b), v3(c) {}
};

struct BoundingBox {
    Point3D min_point, max_point;
    bool is_valid = false;
};

// Essential UI types  
struct Color {
    float r, g, b, a;
    Color(float r = 1, float g = 1, float b = 1, float a = 1) : r(r), g(g), b(b), a(a) {}
};

struct ViewConfig {
    enum Mode { SOLID, WIREFRAME, XRAY };
    Mode view_mode = SOLID;
    int filament_preset = 0;
    Color filament_color = Color(1, 1, 1, 1);
};

} // namespace turbo_snail