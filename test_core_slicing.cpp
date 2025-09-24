/**
 * @file test_core_slicing.cpp
 * @brief Simple test for core slicing functionality
 */

#include "engine/slice_engine.hpp"
#include "config/gcode/print_config.hpp"
#include "geometry/geometry_types.hpp"
#include "utils/logging.hpp"
#include <iostream>

using namespace turbo_snail;

// Create a simple test cube mesh
geometry::Mesh create_test_cube_mesh() {
    geometry::Mesh mesh;

    // Define a 20x20x20 cube centered at origin
    // Vertices
    std::vector<geometry::Point3D> vertices = {
        {-10, -10, 0}, {10, -10, 0}, {10, 10, 0}, {-10, 10, 0},   // bottom face
        {-10, -10, 20}, {10, -10, 20}, {10, 10, 20}, {-10, 10, 20}  // top face
    };

    // Triangles (12 triangles for a cube)
    std::vector<geometry::Triangle> triangles = {
        // Bottom face
        {vertices[0], vertices[1], vertices[2]},
        {vertices[0], vertices[2], vertices[3]},
        // Top face
        {vertices[4], vertices[6], vertices[5]},
        {vertices[4], vertices[7], vertices[6]},
        // Front face
        {vertices[0], vertices[4], vertices[5]},
        {vertices[0], vertices[5], vertices[1]},
        // Back face
        {vertices[2], vertices[6], vertices[7]},
        {vertices[2], vertices[7], vertices[3]},
        // Left face
        {vertices[0], vertices[3], vertices[7]},
        {vertices[0], vertices[7], vertices[4]},
        // Right face
        {vertices[1], vertices[5], vertices[6]},
        {vertices[1], vertices[6], vertices[2]}
    };

    mesh.triangles = triangles;
    return mesh;
}

// Create basic print configuration
config::PrintConfig create_test_config() {
    config::PrintConfig config;

    // Basic settings
    config.layer_height = 0.2;
    config.first_layer_height = 0.3;
    config.line_width = 0.4;
    config.nozzle_diameter = 0.4;
    config.perimeter_count = 2;
    config.infill_density = 0.2;
    config.infill_pattern = "grid";
    config.print_speed = 50.0;
    config.first_layer_speed = 25.0;

    // Disable advanced features for testing
    config.enable_vase_mode = false;
    config.enable_support = false;
    config.enable_support_generation = false;
    config.adaptive_layer_heights = false;
    config.enable_ironing = false;

    return config;
}

int main() {
    std::cout << "Testing TurboSnail Core Slicing Engine..." << std::endl;

    // Setup logging
    auto& logger = utils::Logger::instance();
    logger.set_level(utils::LogLevel::INFO);

    try {
        // Create test data
        geometry::Mesh test_mesh = create_test_cube_mesh();
        config::PrintConfig test_config = create_test_config();

        std::cout << "Created test mesh with " << test_mesh.triangles.size() << " triangles" << std::endl;

        // Create slice engine
        engine::SliceEngineConfig engine_config;
        engine::SliceEngine slice_engine(engine_config);

        std::cout << "Slice engine created successfully" << std::endl;

        // Perform slicing
        std::cout << "Starting slicing operation..." << std::endl;
        engine::SliceResult result = slice_engine.slice_mesh(test_mesh, test_config);

        if (result.success) {
            std::cout << "✅ Slicing completed successfully!" << std::endl;
            std::cout << "   - Total layers: " << result.total_layers << std::endl;
            std::cout << "   - Total height: " << result.total_height << " mm" << std::endl;
            std::cout << "   - Slicing time: " << result.slicing_time << " seconds" << std::endl;
            std::cout << "   - Estimated print time: " << result.total_print_time << " seconds" << std::endl;
            std::cout << "   - Estimated material usage: " << result.total_material_usage << " mm³" << std::endl;
        } else {
            std::cout << "❌ Slicing failed: " << result.error_message << std::endl;
            return 1;
        }

    } catch (const std::exception& e) {
        std::cout << "❌ Exception occurred: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "Test completed successfully!" << std::endl;
    return 0;
}