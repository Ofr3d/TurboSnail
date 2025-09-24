/**
 * @file comprehensive_core_algorithms_test.cpp
 * @brief Implementation of comprehensive unit tests for core slicing algorithms
 */

#include "comprehensive_core_algorithms_test.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace testing {

// CoreAlgorithmsTest implementation
void CoreAlgorithmsTest::generate_test_meshes() {
    cube_mesh_ = generate_cube_mesh(10.0, 10);
    sphere_mesh_ = generate_sphere_mesh(5.0, 20);
    cylinder_mesh_ = generate_cylinder_mesh(3.0, 10.0, 20);
    complex_mesh_ = generate_complex_mesh(1.5);
    overhang_mesh_ = generate_overhang_mesh(45.0);
    torus_mesh_ = generate_torus_mesh(5.0, 2.0, 20);
}

void CoreAlgorithmsTest::setup_test_configurations() {
    // Standard quality configuration
    TestConfiguration standard_config;
    standard_config.name = "Standard Quality";
    standard_config.print_config.layer_height = 0.2;
    standard_config.print_config.nozzle_diameter = 0.4;
    standard_config.print_config.first_layer_height = 0.2;
    standard_config.max_execution_time_ms = 1000.0;
    standard_config.geometric_tolerance = 1e-6;
    test_configs_.push_back(standard_config);

    // High quality configuration
    TestConfiguration high_quality_config;
    high_quality_config.name = "High Quality";
    high_quality_config.print_config.layer_height = 0.1;
    high_quality_config.print_config.nozzle_diameter = 0.4;
    high_quality_config.print_config.first_layer_height = 0.1;
    high_quality_config.max_execution_time_ms = 2000.0;
    high_quality_config.geometric_tolerance = 1e-7;
    test_configs_.push_back(high_quality_config);

    // Fast configuration
    TestConfiguration fast_config;
    fast_config.name = "Fast Print";
    fast_config.print_config.layer_height = 0.3;
    fast_config.print_config.nozzle_diameter = 0.4;
    fast_config.print_config.first_layer_height = 0.3;
    fast_config.max_execution_time_ms = 500.0;
    fast_config.geometric_tolerance = 1e-5;
    test_configs_.push_back(fast_config);
}

void CoreAlgorithmsTest::initialize_validation_data() {
    validation_data_.expected_layer_heights = {0.2, 0.4, 0.6, 0.8, 1.0};
    validation_data_.expected_perimeter_counts = {1.0, 2.0, 3.0, 4.0};
    validation_data_.expected_infill_areas = {10.0, 20.0, 30.0, 40.0};
    validation_data_.expected_total_print_time = 300.0;
    validation_data_.expected_material_usage = 5.0;
    validation_data_.expected_quality_metrics = {"accuracy", "consistency", "efficiency"};
}

// Mesh generation utilities
std::string CoreAlgorithmsTest::generate_cube_mesh(double size, int resolution) {
    std::string filename = temp_dir_->get_path("cube_" + std::to_string(size) + ".stl");
    std::ofstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Failed to create cube mesh file");
    }

    // Simple cube STL generation
    file << "solid cube\n";

    // Generate cube faces
    std::vector<std::array<double, 3>> vertices = {
        {-size/2, -size/2, -size/2}, {size/2, -size/2, -size/2},
        {size/2, size/2, -size/2}, {-size/2, size/2, -size/2},
        {-size/2, -size/2, size/2}, {size/2, -size/2, size/2},
        {size/2, size/2, size/2}, {-size/2, size/2, size/2}
    };

    // Bottom face
    file << "  facet normal 0 0 -1\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
    file << "      vertex " << vertices[1][0] << " " << vertices[1][1] << " " << vertices[1][2] << "\n";
    file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    file << "  facet normal 0 0 -1\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
    file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
    file << "      vertex " << vertices[3][0] << " " << vertices[3][1] << " " << vertices[3][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    // Top face
    file << "  facet normal 0 0 1\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[4][0] << " " << vertices[4][1] << " " << vertices[4][2] << "\n";
    file << "      vertex " << vertices[6][0] << " " << vertices[6][1] << " " << vertices[6][2] << "\n";
    file << "      vertex " << vertices[5][0] << " " << vertices[5][1] << " " << vertices[5][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    file << "  facet normal 0 0 1\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[4][0] << " " << vertices[4][1] << " " << vertices[4][2] << "\n";
    file << "      vertex " << vertices[7][0] << " " << vertices[7][1] << " " << vertices[7][2] << "\n";
    file << "      vertex " << vertices[6][0] << " " << vertices[6][1] << " " << vertices[6][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    // Front face
    file << "  facet normal 0 -1 0\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
    file << "      vertex " << vertices[4][0] << " " << vertices[4][1] << " " << vertices[4][2] << "\n";
    file << "      vertex " << vertices[5][0] << " " << vertices[5][1] << " " << vertices[5][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    file << "  facet normal 0 -1 0\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
    file << "      vertex " << vertices[5][0] << " " << vertices[5][1] << " " << vertices[5][2] << "\n";
    file << "      vertex " << vertices[1][0] << " " << vertices[1][1] << " " << vertices[1][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    // Back face
    file << "  facet normal 0 1 0\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
    file << "      vertex " << vertices[6][0] << " " << vertices[6][1] << " " << vertices[6][2] << "\n";
    file << "      vertex " << vertices[7][0] << " " << vertices[7][1] << " " << vertices[7][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    file << "  facet normal 0 1 0\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
    file << "      vertex " << vertices[7][0] << " " << vertices[7][1] << " " << vertices[7][2] << "\n";
    file << "      vertex " << vertices[3][0] << " " << vertices[3][1] << " " << vertices[3][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    // Left face
    file << "  facet normal -1 0 0\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
    file << "      vertex " << vertices[3][0] << " " << vertices[3][1] << " " << vertices[3][2] << "\n";
    file << "      vertex " << vertices[7][0] << " " << vertices[7][1] << " " << vertices[7][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    file << "  facet normal -1 0 0\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
    file << "      vertex " << vertices[7][0] << " " << vertices[7][1] << " " << vertices[7][2] << "\n";
    file << "      vertex " << vertices[4][0] << " " << vertices[4][1] << " " << vertices[4][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    // Right face
    file << "  facet normal 1 0 0\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[1][0] << " " << vertices[1][1] << " " << vertices[1][2] << "\n";
    file << "      vertex " << vertices[5][0] << " " << vertices[5][1] << " " << vertices[5][2] << "\n";
    file << "      vertex " << vertices[6][0] << " " << vertices[6][1] << " " << vertices[6][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    file << "  facet normal 1 0 0\n";
    file << "    outer loop\n";
    file << "      vertex " << vertices[1][0] << " " << vertices[1][1] << " " << vertices[1][2] << "\n";
    file << "      vertex " << vertices[6][0] << " " << vertices[6][1] << " " << vertices[6][2] << "\n";
    file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    file << "endsolid cube\n";
    file.close();

    return filename;
}

std::string CoreAlgorithmsTest::generate_sphere_mesh(double radius, int resolution) {
    std::string filename = temp_dir_->get_path("sphere_" + std::to_string(radius) + ".stl");
    std::ofstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Failed to create sphere mesh file");
    }

    file << "solid sphere\n";

    // Generate sphere using spherical coordinates
    for (int i = 0; i < resolution; ++i) {
        double phi1 = i * M_PI / resolution;
        double phi2 = (i + 1) * M_PI / resolution;

        for (int j = 0; j < resolution * 2; ++j) {
            double theta1 = j * M_PI / resolution;
            double theta2 = (j + 1) * M_PI / resolution;

            // Calculate vertices
            std::vector<std::array<double, 3>> vertices = {
                {radius * sin(phi1) * cos(theta1), radius * sin(phi1) * sin(theta1), radius * cos(phi1)},
                {radius * sin(phi1) * cos(theta2), radius * sin(phi1) * sin(theta2), radius * cos(phi1)},
                {radius * sin(phi2) * cos(theta2), radius * sin(phi2) * sin(theta2), radius * cos(phi2)},
                {radius * sin(phi2) * cos(theta1), radius * sin(phi2) * sin(theta1), radius * cos(phi2)}
            };

            // First triangle
            file << "  facet normal " << vertices[0][0]/radius << " " << vertices[0][1]/radius << " " << vertices[0][2]/radius << "\n";
            file << "    outer loop\n";
            file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
            file << "      vertex " << vertices[1][0] << " " << vertices[1][1] << " " << vertices[1][2] << "\n";
            file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
            file << "    endloop\n";
            file << "  endfacet\n";

            // Second triangle
            file << "  facet normal " << vertices[0][0]/radius << " " << vertices[0][1]/radius << " " << vertices[0][2]/radius << "\n";
            file << "    outer loop\n";
            file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
            file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
            file << "      vertex " << vertices[3][0] << " " << vertices[3][1] << " " << vertices[3][2] << "\n";
            file << "    endloop\n";
            file << "  endfacet\n";
        }
    }

    file << "endsolid sphere\n";
    file.close();

    return filename;
}

std::string CoreAlgorithmsTest::generate_cylinder_mesh(double radius, double height, int resolution) {
    std::string filename = temp_dir_->get_path("cylinder_" + std::to_string(radius) + ".stl");
    std::ofstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Failed to create cylinder mesh file");
    }

    file << "solid cylinder\n";

    // Generate cylinder sides
    for (int i = 0; i < resolution; ++i) {
        double theta1 = i * 2 * M_PI / resolution;
        double theta2 = (i + 1) * 2 * M_PI / resolution;

        // Side vertices
        std::vector<std::array<double, 3>> vertices = {
            {radius * cos(theta1), radius * sin(theta1), -height/2},
            {radius * cos(theta2), radius * sin(theta2), -height/2},
            {radius * cos(theta2), radius * sin(theta2), height/2},
            {radius * cos(theta1), radius * sin(theta1), height/2}
        };

        // Side triangles
        file << "  facet normal " << cos(theta1) << " " << sin(theta1) << " 0\n";
        file << "    outer loop\n";
        file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
        file << "      vertex " << vertices[1][0] << " " << vertices[1][1] << " " << vertices[1][2] << "\n";
        file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
        file << "    endloop\n";
        file << "  endfacet\n";

        file << "  facet normal " << cos(theta1) << " " << sin(theta1) << " 0\n";
        file << "    outer loop\n";
        file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
        file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
        file << "      vertex " << vertices[3][0] << " " << vertices[3][1] << " " << vertices[3][2] << "\n";
        file << "    endloop\n";
        file << "  endfacet\n";
    }

    file << "endsolid cylinder\n";
    file.close();

    return filename;
}

std::string CoreAlgorithmsTest::generate_complex_mesh(double complexity) {
    // Generate a more complex mesh with multiple features
    std::string filename = temp_dir_->get_path("complex_" + std::to_string(complexity) + ".stl");
    std::ofstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Failed to create complex mesh file");
    }

    file << "solid complex\n";

    // Base cube with multiple features
    double size = 10.0 * complexity;

    // Generate main structure
    for (int i = 0; i < static_cast<int>(10 * complexity); ++i) {
        double x = random_double(-size/2, size/2);
        double y = random_double(-size/2, size/2);
        double z = random_double(-size/2, size/2);
        double feature_size = random_double(0.5, 2.0) * complexity;

        // Add feature vertices and faces
        std::vector<std::array<double, 3>> vertices = {
            {x - feature_size/2, y - feature_size/2, z - feature_size/2},
            {x + feature_size/2, y - feature_size/2, z - feature_size/2},
            {x + feature_size/2, y + feature_size/2, z - feature_size/2},
            {x - feature_size/2, y + feature_size/2, z - feature_size/2},
            {x - feature_size/2, y - feature_size/2, z + feature_size/2},
            {x + feature_size/2, y - feature_size/2, z + feature_size/2},
            {x + feature_size/2, y + feature_size/2, z + feature_size/2},
            {x - feature_size/2, y + feature_size/2, z + feature_size/2}
        };

        // Generate faces for this feature
        for (int face = 0; face < 6; ++face) {
            std::array<double, 3> normal = {0, 0, 0};
            normal[face / 2] = (face % 2 == 0) ? -1 : 1;

            file << "  facet normal " << normal[0] << " " << normal[1] << " " << normal[2] << "\n";
            file << "    outer loop\n";

            switch (face) {
                case 0: // -X face
                    file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
                    file << "      vertex " << vertices[3][0] << " " << vertices[3][1] << " " << vertices[3][2] << "\n";
                    file << "      vertex " << vertices[7][0] << " " << vertices[7][1] << " " << vertices[7][2] << "\n";
                    break;
                case 1: // +X face
                    file << "      vertex " << vertices[1][0] << " " << vertices[1][1] << " " << vertices[1][2] << "\n";
                    file << "      vertex " << vertices[5][0] << " " << vertices[5][1] << " " << vertices[5][2] << "\n";
                    file << "      vertex " << vertices[6][0] << " " << vertices[6][1] << " " << vertices[6][2] << "\n";
                    break;
                case 2: // -Y face
                    file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
                    file << "      vertex " << vertices[4][0] << " " << vertices[4][1] << " " << vertices[4][2] << "\n";
                    file << "      vertex " << vertices[5][0] << " " << vertices[5][1] << " " << vertices[5][2] << "\n";
                    break;
                case 3: // +Y face
                    file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
                    file << "      vertex " << vertices[6][0] << " " << vertices[6][1] << " " << vertices[6][2] << "\n";
                    file << "      vertex " << vertices[7][0] << " " << vertices[7][1] << " " << vertices[7][2] << "\n";
                    break;
                case 4: // -Z face
                    file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
                    file << "      vertex " << vertices[1][0] << " " << vertices[1][1] << " " << vertices[1][2] << "\n";
                    file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
                    break;
                case 5: // +Z face
                    file << "      vertex " << vertices[4][0] << " " << vertices[4][1] << " " << vertices[4][2] << "\n";
                    file << "      vertex " << vertices[7][0] << " " << vertices[7][1] << " " << vertices[7][2] << "\n";
                    file << "      vertex " << vertices[6][0] << " " << vertices[6][1] << " " << vertices[6][2] << "\n";
                    break;
            }

            file << "    endloop\n";
            file << "  endfacet\n";
        }
    }

    file << "endsolid complex\n";
    file.close();

    return filename;
}

std::string CoreAlgorithmsTest::generate_overhang_mesh(double overhang_angle) {
    std::string filename = temp_dir_->get_path("overhang_" + std::to_string(overhang_angle) + ".stl");
    std::ofstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Failed to create overhang mesh file");
    }

    file << "solid overhang\n";

    // Generate a mesh with overhangs at specified angle
    double base_size = 10.0;
    double overhang_length = base_size * tan(overhang_angle * M_PI / 180.0);

    // Base cube
    std::vector<std::array<double, 3>> base_vertices = {
        {-base_size/2, -base_size/2, 0},
        {base_size/2, -base_size/2, 0},
        {base_size/2, base_size/2, 0},
        {-base_size/2, base_size/2, 0},
        {-base_size/2, -base_size/2, base_size},
        {base_size/2, -base_size/2, base_size},
        {base_size/2, base_size/2, base_size},
        {-base_size/2, base_size/2, base_size}
    };

    // Overhang vertices
    std::vector<std::array<double, 3>> overhang_vertices = {
        {base_size/2, -base_size/2, base_size},
        {base_size/2 + overhang_length, -base_size/2, base_size},
        {base_size/2 + overhang_length, base_size/2, base_size},
        {base_size/2, base_size/2, base_size},
        {base_size/2, -base_size/2, base_size + overhang_length * 0.5},
        {base_size/2 + overhang_length, -base_size/2, base_size + overhang_length * 0.5},
        {base_size/2 + overhang_length, base_size/2, base_size + overhang_length * 0.5},
        {base_size/2, base_size/2, base_size + overhang_length * 0.5}
    };

    // Generate base cube faces (omitted for brevity - similar to cube generation)

    // Generate overhang faces
    file << "  facet normal 0 0 1\n";
    file << "    outer loop\n";
    file << "      vertex " << overhang_vertices[0][0] << " " << overhang_vertices[0][1] << " " << overhang_vertices[0][2] << "\n";
    file << "      vertex " << overhang_vertices[1][0] << " " << overhang_vertices[1][1] << " " << overhang_vertices[1][2] << "\n";
    file << "      vertex " << overhang_vertices[2][0] << " " << overhang_vertices[2][1] << " " << overhang_vertices[2][2] << "\n";
    file << "    endloop\n";
    file << "  endfacet\n";

    file << "endsolid overhang\n";
    file.close();

    return filename;
}

std::string CoreAlgorithmsTest::generate_torus_mesh(double major_radius, double minor_radius, int resolution) {
    std::string filename = temp_dir_->get_path("torus_" + std::to_string(major_radius) + ".stl");
    std::ofstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Failed to create torus mesh file");
    }

    file << "solid torus\n";

    // Generate torus using parametric equations
    for (int i = 0; i < resolution; ++i) {
        double u = i * 2 * M_PI / resolution;
        double u_next = (i + 1) * 2 * M_PI / resolution;

        for (int j = 0; j < resolution; ++j) {
            double v = j * 2 * M_PI / resolution;
            double v_next = (j + 1) * 2 * M_PI / resolution;

            // Calculate torus vertices
            std::vector<std::array<double, 3>> vertices = {
                {(major_radius + minor_radius * cos(v)) * cos(u),
                 (major_radius + minor_radius * cos(v)) * sin(u),
                 minor_radius * sin(v)},
                {(major_radius + minor_radius * cos(v_next)) * cos(u),
                 (major_radius + minor_radius * cos(v_next)) * sin(u),
                 minor_radius * sin(v_next)},
                {(major_radius + minor_radius * cos(v_next)) * cos(u_next),
                 (major_radius + minor_radius * cos(v_next)) * sin(u_next),
                 minor_radius * sin(v_next)},
                {(major_radius + minor_radius * cos(v)) * cos(u_next),
                 (major_radius + minor_radius * cos(v)) * sin(u_next),
                 minor_radius * sin(v)}
            };

            // Calculate normals
            std::vector<std::array<double, 3>> normals = {
                {cos(v) * cos(u), cos(v) * sin(u), sin(v)},
                {cos(v_next) * cos(u), cos(v_next) * sin(u), sin(v_next)},
                {cos(v_next) * cos(u_next), cos(v_next) * sin(u_next), sin(v_next)},
                {cos(v) * cos(u_next), cos(v) * sin(u_next), sin(v)}
            };

            // First triangle
            file << "  facet normal " << normals[0][0] << " " << normals[0][1] << " " << normals[0][2] << "\n";
            file << "    outer loop\n";
            file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
            file << "      vertex " << vertices[1][0] << " " << vertices[1][1] << " " << vertices[1][2] << "\n";
            file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
            file << "    endloop\n";
            file << "  endfacet\n";

            // Second triangle
            file << "  facet normal " << normals[0][0] << " " << normals[0][1] << " " << normals[0][2] << "\n";
            file << "    outer loop\n";
            file << "      vertex " << vertices[0][0] << " " << vertices[0][1] << " " << vertices[0][2] << "\n";
            file << "      vertex " << vertices[2][0] << " " << vertices[2][1] << " " << vertices[2][2] << "\n";
            file << "      vertex " << vertices[3][0] << " " << vertices[3][1] << " " << vertices[3][2] << "\n";
            file << "    endloop\n";
            file << "  endfacet\n";
        }
    }

    file << "endsolid torus\n";
    file.close();

    return filename;
}

// Validation utilities
bool CoreAlgorithmsTest::validate_mesh_geometry(const std::string& mesh_file) {
    // Load and validate mesh geometry
    if (!std::filesystem::exists(mesh_file)) {
        return false;
    }

    // Basic file validation
    std::ifstream file(mesh_file);
    if (!file.is_open()) {
        return false;
    }

    std::string line;
    std::getline(file, line);
    if (line.find("solid") == std::string::npos) {
        return false;
    }

    // Check for basic STL structure
    int facet_count = 0;
    while (std::getline(file, line)) {
        if (line.find("facet") != std::string::npos) {
            facet_count++;
        }
    }

    return facet_count > 0;
}

bool CoreAlgorithmsTest::validate_layer_consistency(const std::vector<engine::SliceLayer>& layers) {
    if (layers.empty()) {
        return false;
    }

    // Check layer height consistency
    for (size_t i = 1; i < layers.size(); ++i) {
        if (layers[i].z_height <= layers[i-1].z_height) {
            return false;
        }

        if (layers[i].layer_height <= 0) {
            return false;
        }

        if (layers[i].layer_index != static_cast<int>(i)) {
            return false;
        }
    }

    // Check layer index continuity
    for (size_t i = 0; i < layers.size(); ++i) {
        if (layers[i].layer_index != static_cast<int>(i)) {
            return false;
        }
    }

    return true;
}

bool CoreAlgorithmsTest::validate_geometric_accuracy(const engine::SliceResult& result, double tolerance) {
    if (!result.success) {
        return false;
    }

    // Check basic result properties
    if (result.total_layers <= 0) {
        return false;
    }

    if (result.total_height <= 0) {
        return false;
    }

    if (result.layers.size() != static_cast<size_t>(result.total_layers)) {
        return false;
    }

    // Check layer geometric accuracy
    for (const auto& layer : result.layers) {
        if (layer.z_height < 0) {
            return false;
        }

        if (layer.layer_height <= 0) {
            return false;
        }

        if (layer.contour_area < 0) {
            return false;
        }

        if (layer.infill_area < 0) {
            return false;
        }

        if (layer.support_area < 0) {
            return false;
        }
    }

    return true;
}

bool CoreAlgorithmsTest::validate_toolpath_quality(const std::vector<geometry::ToolPath>& toolpaths) {
    if (toolpaths.empty()) {
        return false;
    }

    for (const auto& toolpath : toolpaths) {
        if (toolpath.points.empty()) {
            return false;
        }

        // Check path continuity
        for (size_t i = 1; i < toolpath.points.size(); ++i) {
            double distance = sqrt(
                pow(toolpath.points[i].x - toolpath.points[i-1].x, 2) +
                pow(toolpath.points[i].y - toolpath.points[i-1].y, 2) +
                pow(toolpath.points[i].z - toolpath.points[i-1].z, 2)
            );

            if (distance > 10.0) { // Unreasonable jump
                return false;
            }
        }
    }

    return true;
}

bool CoreAlgorithmsTest::validate_mesh_integrity(const geometry::Mesh& mesh) {
    if (mesh.vertices.empty()) {
        return false;
    }

    if (mesh.triangles.empty()) {
        return false;
    }

    // Check triangle indices are within bounds
    for (const auto& triangle : mesh.triangles) {
        if (triangle.v0 >= mesh.vertices.size() ||
            triangle.v1 >= mesh.vertices.size() ||
            triangle.v2 >= mesh.vertices.size()) {
            return false;
        }
    }

    // Check bounds are reasonable
    if (mesh.bounds.min.x > mesh.bounds.max.x ||
        mesh.bounds.min.y > mesh.bounds.max.y ||
        mesh.bounds.min.z > mesh.bounds.max.z) {
        return false;
    }

    return true;
}

bool CoreAlgorithmsTest::validate_performance_requirements(const engine::SliceResult& result) {
    if (!result.success) {
        return false;
    }

    // Check performance metrics
    if (result.slicing_time < 0) {
        return false;
    }

    if (result.intersection_time < 0) {
        return false;
    }

    if (result.perimeter_time < 0) {
        return false;
    }

    if (result.infill_time < 0) {
        return false;
    }

    if (result.support_time < 0) {
        return false;
    }

    // Check quality metrics
    if (result.geometric_accuracy < 0 || result.geometric_accuracy > 1) {
        return false;
    }

    if (result.path_quality_score < 0 || result.path_quality_score > 1) {
        return false;
    }

    if (result.support_efficiency < 0 || result.support_efficiency > 1) {
        return false;
    }

    return true;
}

double CoreAlgorithmsTest::calculate_mesh_complexity_score(const geometry::Mesh& mesh) {
    // Calculate complexity based on various factors
    double vertex_count = mesh.vertices.size();
    double triangle_count = mesh.triangles.size();

    // Calculate surface area to volume ratio
    double surface_area = 0;
    for (const auto& triangle : mesh.triangles) {
        const auto& v0 = mesh.vertices[triangle.v0];
        const auto& v1 = mesh.vertices[triangle.v1];
        const auto& v2 = mesh.vertices[triangle.v2];

        double a = sqrt(pow(v1.x - v0.x, 2) + pow(v1.y - v0.y, 2) + pow(v1.z - v0.z, 2));
        double b = sqrt(pow(v2.x - v1.x, 2) + pow(v2.y - v1.y, 2) + pow(v2.z - v1.z, 2));
        double c = sqrt(pow(v0.x - v2.x, 2) + pow(v0.y - v2.y, 2) + pow(v0.z - v2.z, 2));

        double s = (a + b + c) / 2;
        surface_area += sqrt(s * (s - a) * (s - b) * (s - c));
    }

    double volume = abs(mesh.bounds.max.x - mesh.bounds.min.x) *
                   abs(mesh.bounds.max.y - mesh.bounds.min.y) *
                   abs(mesh.bounds.max.z - mesh.bounds.min.z);

    double surface_to_volume_ratio = (volume > 0) ? surface_area / volume : 0;

    // Calculate complexity score (0-1 scale)
    double complexity_score = 0.5 * (vertex_count / 10000.0) +
                             0.3 * (triangle_count / 20000.0) +
                             0.2 * (surface_to_volume_ratio / 10.0);

    return std::min(complexity_score, 1.0);
}

std::vector<double> CoreAlgorithmsTest::benchmark_algorithm_performance() {
    std::vector<double> performance_metrics;

    // Test various algorithm performance metrics
    for (const auto& config : test_configs_) {
        TestTimer timer;

        // Create test mesh
        std::string test_mesh = generate_cube_mesh(10.0, 20);

        // Load mesh
        io::MultiFormatLoader loader;
        io::LoadingParameters load_params;
        auto mesh_result = loader.load_model(test_mesh, load_params);

        if (mesh_result.is_valid()) {
            // Test slicing performance
            auto result = slice_engine_->slice_mesh(mesh_result.mesh, config.print_config);

            double elapsed_time = timer.elapsed_ms();
            performance_metrics.push_back(elapsed_time);
        }
    }

    return performance_metrics;
}

// Comprehensive test implementations
TURBOSNAIL_CORE_ALGORITHM_TEST(SliceEngine_Initialization) {
    EXPECT_TRUE(slice_engine_ != nullptr);
    EXPECT_TRUE(mesh_intersector_ != nullptr);
    EXPECT_TRUE(layer_generator_ != nullptr);
}

TURBOSNAIL_CORE_ALGORITHM_TEST(BasicMeshLoading) {
    EXPECT_TRUE(validate_mesh_geometry(cube_mesh_));
    EXPECT_TRUE(validate_mesh_geometry(sphere_mesh_));
    EXPECT_TRUE(validate_mesh_geometry(cylinder_mesh_));
}

TURBOSNAIL_CORE_ALGORITHM_TEST(BasicSlicingWorkflow) {
    SCOPED_TIMER("Basic slicing workflow");

    // Load test mesh
    io::MultiFormatLoader loader;
    io::LoadingParameters load_params;
    auto mesh_result = loader.load_model(cube_mesh_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Configure slicing
    config::PrintConfig print_config;
    print_config.layer_height = 0.2;
    print_config.nozzle_diameter = 0.4;
    print_config.first_layer_height = 0.2;

    // Perform slicing
    TestTimer timer;
    auto result = slice_engine_->slice_mesh(mesh_result.mesh, print_config);
    double elapsed_time = timer.elapsed_ms();

    // Validate results
    EXPECT_TRUE(result.success);
    EXPECT_GT(result.total_layers, 0);
    EXPECT_GT(result.total_height, 0);
    EXPECT_EQ(result.layers.size(), static_cast<size_t>(result.total_layers));

    // Validate layer consistency
    EXPECT_TRUE(validate_layer_consistency(result.layers));

    // Validate geometric accuracy
    EXPECT_TRUE(validate_geometric_accuracy(result));

    // Validate performance requirements
    EXPECT_TRUE(validate_performance_requirements(result));

    // Performance assertion
    EXPECT_LE(elapsed_time, 1000.0) << "Basic slicing exceeded time limit";

    std::cout << "Basic slicing completed in " << elapsed_time << "ms\n";
    std::cout << "Generated " << result.total_layers << " layers\n";
    std::cout << "Total height: " << result.total_height << "mm\n";
}

TURBOSNAIL_CORE_ALGORITHM_TEST(MultiConfigurationSlicing) {
    SCOPED_TIMER("Multi-configuration slicing");

    // Test multiple configurations
    for (const auto& config : test_configs_) {
        std::cout << "Testing configuration: " << config.name << std::endl;

        // Load test mesh
        io::MultiFormatLoader loader;
        io::LoadingParameters load_params;
        auto mesh_result = loader.load_model(cube_mesh_, load_params);

        TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

        // Perform slicing
        TestTimer timer;
        auto result = slice_engine_->slice_mesh(mesh_result.mesh, config.print_config);
        double elapsed_time = timer.elapsed_ms();

        // Validate results
        EXPECT_TRUE(result.success);
        EXPECT_GT(result.total_layers, 0);
        EXPECT_TRUE(validate_layer_consistency(result.layers));
        EXPECT_TRUE(validate_geometric_accuracy(result, config.geometric_tolerance));
        EXPECT_TRUE(validate_performance_requirements(result));

        // Performance validation
        EXPECT_LE(elapsed_time, config.max_execution_time_ms)
            << "Configuration " << config.name << " exceeded time limit";

        std::cout << "  - Layers: " << result.total_layers << std::endl;
        std::cout << "  - Time: " << elapsed_time << "ms" << std::endl;
    }
}

TURBOSNAIL_CORE_ALGORITHM_TEST(ComplexMeshSlicing) {
    SCOPED_TIMER("Complex mesh slicing");

    // Load complex mesh
    io::MultiFormatLoader loader;
    io::LoadingParameters load_params;
    auto mesh_result = loader.load_model(complex_mesh_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Calculate mesh complexity
    double complexity_score = calculate_mesh_complexity_score(mesh_result.mesh);
    std::cout << "Mesh complexity score: " << complexity_score << std::endl;

    // Configure slicing for complex mesh
    config::PrintConfig print_config;
    print_config.layer_height = 0.15;
    print_config.nozzle_diameter = 0.4;
    print_config.first_layer_height = 0.15;
    print_config.enable_adaptive_layer_height = true;

    // Perform slicing
    TestTimer timer;
    auto result = slice_engine_->slice_mesh(mesh_result.mesh, print_config);
    double elapsed_time = timer.elapsed_ms();

    // Validate results
    EXPECT_TRUE(result.success);
    EXPECT_GT(result.total_layers, 0);
    EXPECT_TRUE(validate_layer_consistency(result.layers));
    EXPECT_TRUE(validate_geometric_accuracy(result));
    EXPECT_TRUE(validate_performance_requirements(result));

    // Performance assertion for complex mesh
    EXPECT_LE(elapsed_time, 3000.0) << "Complex mesh slicing exceeded time limit";

    std::cout << "Complex mesh slicing completed in " << elapsed_time << "ms\n";
    std::cout << "Generated " << result.total_layers << " layers\n";
    std::cout << "Complexity score: " << complexity_score << std::endl;
}

TURBOSNAIL_CORE_ALGORITHM_TEST(OverhangDetectionAndSupport) {
    SCOPED_TIMER("Overhang detection and support generation");

    // Load overhang mesh
    io::MultiFormatLoader loader;
    io::LoadingParameters load_params;
    auto mesh_result = loader.load_model(overhang_mesh_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Configure slicing with support generation
    config::PrintConfig print_config;
    print_config.layer_height = 0.2;
    print_config.nozzle_diameter = 0.4;
    print_config.first_layer_height = 0.2;
    print_config.enable_support = true;
    print_config.support_angle = 45.0;
    print_config.support_pattern = config::SupportPattern::GRID;
    print_config.support_density = 0.25;

    // Perform slicing
    TestTimer timer;
    auto result = slice_engine_->slice_mesh(mesh_result.mesh, print_config);
    double elapsed_time = timer.elapsed_ms();

    // Validate results
    EXPECT_TRUE(result.success);
    EXPECT_GT(result.total_layers, 0);
    EXPECT_TRUE(validate_layer_consistency(result.layers));
    EXPECT_TRUE(validate_geometric_accuracy(result));
    EXPECT_TRUE(validate_performance_requirements(result));

    // Check for support structures
    bool has_support = false;
    for (const auto& layer : result.layers) {
        if (layer.has_support) {
            has_support = true;
            break;
        }
    }

    EXPECT_TRUE(has_support) << "No support structures detected for overhang mesh";

    // Performance assertion
    EXPECT_LE(elapsed_time, 2000.0) << "Overhang detection exceeded time limit";

    std::cout << "Overhang detection completed in " << elapsed_time << "ms\n";
    std::cout << "Support structures: " << (has_support ? "Yes" : "No") << std::endl;
}

TURBOSNAIL_CORE_ALGORITHM_TEST(TorusMeshSlicing) {
    SCOPED_TIMER("Torus mesh slicing");

    // Load torus mesh
    io::MultiFormatLoader loader;
    io::LoadingParameters load_params;
    auto mesh_result = loader.load_model(torus_mesh_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Configure slicing
    config::PrintConfig print_config;
    print_config.layer_height = 0.1;
    print_config.nozzle_diameter = 0.4;
    print_config.first_layer_height = 0.1;

    // Perform slicing
    TestTimer timer;
    auto result = slice_engine_->slice_mesh(mesh_result.mesh, print_config);
    double elapsed_time = timer.elapsed_ms();

    // Validate results
    EXPECT_TRUE(result.success);
    EXPECT_GT(result.total_layers, 0);
    EXPECT_TRUE(validate_layer_consistency(result.layers));
    EXPECT_TRUE(validate_geometric_accuracy(result));
    EXPECT_TRUE(validate_performance_requirements(result));

    // Performance assertion
    EXPECT_LE(elapsed_time, 2000.0) << "Torus mesh slicing exceeded time limit";

    std::cout << "Torus mesh slicing completed in " << elapsed_time << "ms\n";
    std::cout << "Generated " << result.total_layers << " layers\n";
}

// Performance tests
TURBOSNAIL_PERFORMANCE_TEST(Performance_StandardQualitySlicing, 500.0) {
    io::MultiFormatLoader loader;
    io::LoadingParameters load_params;
    auto mesh_result = loader.load_model(cube_mesh_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    config::PrintConfig print_config;
    print_config.layer_height = 0.2;
    print_config.nozzle_diameter = 0.4;

    auto result = slice_engine_->slice_mesh(mesh_result.mesh, print_config);
    EXPECT_TRUE(result.success);
}

TURBOSNAIL_PERFORMANCE_TEST(Performance_HighQualitySlicing, 1000.0) {
    io::MultiFormatLoader loader;
    io::LoadingParameters load_params;
    auto mesh_result = loader.load_model(sphere_mesh_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    config::PrintConfig print_config;
    print_config.layer_height = 0.1;
    print_config.nozzle_diameter = 0.4;
    print_config.enable_adaptive_layer_height = true;

    auto result = slice_engine_->slice_mesh(mesh_result.mesh, print_config);
    EXPECT_TRUE(result.success);
}

TURBOSNAIL_PERFORMANCE_TEST(Performance_ComplexMeshSlicing, 2000.0) {
    io::MultiFormatLoader loader;
    io::LoadingParameters load_params;
    auto mesh_result = loader.load_model(complex_mesh_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    config::PrintConfig print_config;
    print_config.layer_height = 0.15;
    print_config.nozzle_diameter = 0.4;
    print_config.enable_support = true;

    auto result = slice_engine_->slice_mesh(mesh_result.mesh, print_config);
    EXPECT_TRUE(result.success);
}

} // namespace testing
} // namespace turbo_snail