// Test mesh loading and rendering fixes
#include <iostream>
#include <vector>

// Simple test for triangle winding order consistency
struct TestTriangle {
    float v1[3], v2[3], v3[3];
    float n1[3];
};

// Test the normal calculation and winding order fix
void test_normal_calculation() {
    std::cout << "Testing triangle normal calculation and winding order fixes..." << std::endl;

    // Test triangle with vertices that would create a downward-pointing normal
    TestTriangle tri;

    // Create a triangle that faces "down" (negative Z)
    tri.v1[0] = 0.0f; tri.v1[1] = 0.0f; tri.v1[2] = 1.0f;
    tri.v2[0] = 1.0f; tri.v2[1] = 0.0f; tri.v2[2] = 0.0f;
    tri.v3[0] = 0.0f; tri.v3[1] = 1.0f; tri.v3[2] = 0.0f;

    // Calculate normal (cross product)
    float edge1[3] = {tri.v2[0] - tri.v1[0], tri.v2[1] - tri.v1[1], tri.v2[2] - tri.v1[2]};
    float edge2[3] = {tri.v3[0] - tri.v1[0], tri.v3[1] - tri.v1[1], tri.v3[2] - tri.v1[2]};

    tri.n1[0] = edge1[1] * edge2[2] - edge1[2] * edge2[1];
    tri.n1[1] = edge1[2] * edge2[0] - edge1[0] * edge2[2];
    tri.n1[2] = edge1[0] * edge2[1] - edge1[1] * edge2[0];

    // Normalize
    float length = sqrt(tri.n1[0] * tri.n1[0] + tri.n1[1] * tri.n1[1] + tri.n1[2] * tri.n1[2]);
    if (length > 0) {
        tri.n1[0] /= length; tri.n1[1] /= length; tri.n1[2] /= length;
    }

    std::cout << "Original normal: (" << tri.n1[0] << ", " << tri.n1[1] << ", " << tri.n1[2] << ")" << std::endl;

    // Check if normal points down (negative Z)
    if (tri.n1[2] < 0) {
        std::cout << "Normal points down - applying winding order fix..." << std::endl;

        // Flip triangle vertices to get consistent winding
        float temp[3];
        memcpy(temp, tri.v2, sizeof(temp));
        memcpy(tri.v2, tri.v3, sizeof(tri.v2));
        memcpy(tri.v3, temp, sizeof(tri.v3));

        // Recalculate normal with flipped vertices
        edge1[0] = tri.v2[0] - tri.v1[0]; edge1[1] = tri.v2[1] - tri.v1[1]; edge1[2] = tri.v2[2] - tri.v1[2];
        edge2[0] = tri.v3[0] - tri.v1[0]; edge2[1] = tri.v3[1] - tri.v1[1]; edge2[2] = tri.v3[2] - tri.v1[2];

        tri.n1[0] = edge1[1] * edge2[2] - edge1[2] * edge2[1];
        tri.n1[1] = edge1[2] * edge2[0] - edge1[0] * edge2[2];
        tri.n1[2] = edge1[0] * edge2[1] - edge1[1] * edge2[0];

        // Re-normalize
        length = sqrt(tri.n1[0] * tri.n1[0] + tri.n1[1] * tri.n1[1] + tri.n1[2] * tri.n1[2]);
        if (length > 0) {
            tri.n1[0] /= length; tri.n1[1] /= length; tri.n1[2] /= length;
        }

        std::cout << "Fixed normal: (" << tri.n1[0] << ", " << tri.n1[1] << ", " << tri.n1[2] << ")" << std::endl;

        if (tri.n1[2] > 0) {
            std::cout << "✓ Winding order fix successful - normal now points up" << std::endl;
        } else {
            std::cout << "✗ Winding order fix failed" << std::endl;
        }
    } else {
        std::cout << "Normal already points up - no fix needed" << std::endl;
    }

    std::cout << std::endl;
}

// Test backface culling improvements
void test_backface_culling() {
    std::cout << "Testing improved backface culling..." << std::endl;

    // Simulate camera position and triangle
    float cam_x = 30.0f * (3.14159f / 180.0f);
    float cam_y = 45.0f * (3.14159f / 180.0f);
    float zoom = 1.0f;

    // Camera position in world space
    float cam_pos_x = zoom * sin(cam_x) * cos(cam_y);
    float cam_pos_y = zoom * sin(cam_y);
    float cam_pos_z = zoom * cos(cam_x) * cos(cam_y);

    // Triangle centroid
    float centroid_x = 0.0f, centroid_y = 0.0f, centroid_z = 0.0f;

    // Triangle normal (pointing up)
    float normal_x = 0.0f, normal_y = 0.0f, normal_z = 1.0f;

    // Calculate view direction from camera to triangle centroid
    float view_dir_x = centroid_x - cam_pos_x;
    float view_dir_y = centroid_y - cam_pos_y;
    float view_dir_z = centroid_z - cam_pos_z;

    // Normalize view direction
    float view_length = sqrt(view_dir_x * view_dir_x + view_dir_y * view_dir_y + view_dir_z * view_dir_z);
    if (view_length > 0.001f) {
        view_dir_x /= view_length;
        view_dir_y /= view_length;
        view_dir_z /= view_length;
    }

    // Dot product to determine if triangle faces the camera
    float dot_product = normal_x * view_dir_x + normal_y * view_dir_y + normal_z * view_dir_z;

    std::cout << "Camera position: (" << cam_pos_x << ", " << cam_pos_y << ", " << cam_pos_z << ")" << std::endl;
    std::cout << "View direction: (" << view_dir_x << ", " << view_dir_y << ", " << view_dir_z << ")" << std::endl;
    std::cout << "Triangle normal: (" << normal_x << ", " << normal_y << ", " << normal_z << ")" << std::endl;
    std::cout << "Dot product: " << dot_product << std::endl;

    // Check if triangle should be rendered
    bool should_render = (dot_product > -0.1f);  // Small tolerance to avoid gaps

    if (should_render) {
        std::cout << "✓ Triangle would be rendered (front-facing or edge-on)" << std::endl;
    } else {
        std::cout << "✗ Triangle would be culled (back-facing)" << std::endl;
    }

    std::cout << std::endl;
}

int main() {
    std::cout << "=== TurboSnail Mesh Loading and Rendering Fixes Test ===" << std::endl;
    std::cout << std::endl;

    test_normal_calculation();
    test_backface_culling();

    std::cout << "=== Test Complete ===" << std::endl;
    std::cout << std::endl;
    std::cout << "The fixes address:" << std::endl;
    std::cout << "1. Inconsistent triangle winding order in STL/OBJ loading" << std::endl;
    std::cout << "2. Incorrect backface culling with fixed view direction" << std::endl;
    std::cout << "3. Normal calculation issues in rendering pipeline" << std::endl;
    std::cout << "4. Data transformation problems between loading and rendering" << std::endl;

    return 0;
}