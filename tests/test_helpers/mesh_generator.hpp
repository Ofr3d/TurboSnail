/**
 * @file mesh_generator.hpp
 * @brief Header for mesh generation utilities for testing
 */

#ifndef TURBOSNAIL_MESH_GENERATOR_HPP
#define TURBOSNAIL_MESH_GENERATOR_HPP

#include <string>
#include <vector>
#include <array>

namespace turbo_snail {
namespace testing {

// Mesh generation parameters
struct MeshGenerationParams {
    int subdivisions = 0;
    int resolution = 16;
    double base_size = 10.0;
    double noise_level = 0.0;
    int feature_count = 0;
    bool random_seed = false;
    uint32_t seed = 42;
};

// Mesh validation result
struct MeshValidationResult {
    std::string filename;
    bool is_valid;
    std::string error_message;
    size_t triangle_count;
    size_t vertex_count;
    bool is_manifold;
    bool is_closed;
    bool has_consistent_normals;
    double volume;
    double surface_area;
};

// Mesh statistics
struct MeshStatistics {
    std::string filename;
    size_t triangle_count;
    size_t vertex_count;
    std::array<double, 3> bounding_box_min;
    std::array<double, 3> bounding_box_max;
    double volume;
    double surface_area;
    double aspect_ratio;
};

// STL file generation
std::string generate_cube_stl(const std::string& filename, double size = 10.0, const MeshGenerationParams& params = {});
std::string generate_sphere_stl(const std::string& filename, double radius = 5.0, const MeshGenerationParams& params = {});
std::string generate_complex_model_stl(const std::string& filename, const MeshGenerationParams& params = {});

// OBJ file generation
std::string generate_cube_obj(const std::string& filename, double size = 10.0, const MeshGenerationParams& params = {});
std::string generate_benchy_like_obj(const std::string& filename, double scale = 10.0);

// 3MF file generation
std::string generate_cube_3mf(const std::string& filename, double size = 10.0, const MeshGenerationParams& params = {});

// PLY file generation
std::string generate_cube_ply(const std::string& filename, double size = 10.0, const MeshGenerationParams& params = {});

// Mesh validation utilities
MeshValidationResult validate_mesh_stl(const std::string& filename);
MeshValidationResult validate_mesh_obj(const std::string& filename);

// Mesh statistics
MeshStatistics calculate_mesh_statistics(const std::string& filename);

// Test model presets
namespace test_models {
    // Simple test models
    const MeshGenerationParams SIMPLE_CUBE{0, 16, 10.0, 0.0, 0, false, 42};
    const MeshGenerationParams SPHERE{0, 32, 5.0, 0.0, 0, false, 42};
    const MeshGenerationParams SUBDIVIDED_CUBE{2, 16, 10.0, 0.0, 0, false, 42};

    // Complex test models
    const MeshGenerationParams NOISY_CUBE{0, 16, 10.0, 0.5, 10, false, 42};
    const MeshGenerationParams COMPLEX_MODEL{1, 24, 15.0, 1.0, 20, false, 42};
    const MeshGenerationParams HIGH_POLY_SPHERE{0, 64, 8.0, 0.0, 0, false, 42};

    // Performance test models
    const MeshGenerationParams LARGE_CUBE{3, 16, 50.0, 0.0, 0, false, 42};
    const MeshGenerationParams VERY_LARGE_MODEL{4, 32, 100.0, 2.0, 50, false, 42};
}

// File generation convenience functions
inline std::string create_test_cube_stl(const std::string& base_path, double size = 10.0) {
    return generate_cube_stl(base_path + "/test_cube.stl", size, test_models::SIMPLE_CUBE);
}

inline std::string create_test_sphere_stl(const std::string& base_path, double radius = 5.0) {
    return generate_sphere_stl(base_path + "/test_sphere.stl", radius, test_models::SPHERE);
}

inline std::string create_test_complex_stl(const std::string& base_path) {
    return generate_complex_model_stl(base_path + "/test_complex.stl", test_models::COMPLEX_MODEL);
}

} // namespace testing
} // namespace turbo_snail

#endif // TURBOSNAIL_MESH_GENERATOR_HPP