/**
 * @file mesh_generator.cpp
 * @brief Test mesh generation utilities for TurboSnail testing
 */

#include "mesh_generator.hpp"
#include <fstream>
#include <cmath>
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace testing {

// STL file generation
std::string generate_cube_stl(const std::string& filename, double size, const MeshGenerationParams& params) {
    std::ofstream file(filename, std::ios::binary);

    // Write STL header
    std::string header = "Cube STL - " + std::to_string(size) + "mm - TurboSnail Test";
    header.resize(80, ' ');
    file.write(header.c_str(), 80);

    // Write triangle count (12 triangles for a cube, subdivided if needed)
    uint32_t triangle_count = 12 * static_cast<uint32_t>(std::pow(2, params.subdivisions));
    file.write(reinterpret_cast<const char*>(&triangle_count), sizeof(triangle_count));

    // Generate subdivided cube
    std::vector<std::array<double, 3>> vertices;
    std::vector<std::array<int, 3>> triangles;

    generate_subdivided_cube(size, params.subdivisions, vertices, triangles);

    // Write triangles to STL
    for (const auto& tri : triangles) {
        // Calculate normal
        auto v0 = vertices[tri[0]];
        auto v1 = vertices[tri[1]];
        auto v2 = vertices[tri[2]];

        std::array<double, 3> normal = calculate_normal(v0, v1, v2);

        // Write normal
        float normal_f[3] = {static_cast<float>(normal[0]), static_cast<float>(normal[1]), static_cast<float>(normal[2])};
        file.write(reinterpret_cast<const char*>(normal_f), sizeof(normal_f));

        // Write vertices
        for (int vertex_idx : tri) {
            float vertex_f[3] = {
                static_cast<float>(vertices[vertex_idx][0]),
                static_cast<float>(vertices[vertex_idx][1]),
                static_cast<float>(vertices[vertex_idx][2])
            };
            file.write(reinterpret_cast<const char*>(vertex_f), sizeof(vertex_f));
        }

        // Write attribute byte count
        uint16_t attribute_count = 0;
        file.write(reinterpret_cast<const char*>(&attribute_count), sizeof(attribute_count));
    }

    file.close();
    return filename;
}

std::string generate_sphere_stl(const std::string& filename, double radius, const MeshGenerationParams& params) {
    std::ofstream file(filename, std::ios::binary);

    // Write STL header
    std::string header = "Sphere STL - " + std::to_string(radius) + "mm - TurboSnail Test";
    header.resize(80, ' ');
    file.write(header.c_str(), 80);

    // Generate sphere vertices and triangles
    std::vector<std::array<double, 3>> vertices;
    std::vector<std::array<int, 3>> triangles;

    generate_sphere(radius, params.resolution, vertices, triangles);

    uint32_t triangle_count = static_cast<uint32_t>(triangles.size());
    file.write(reinterpret_cast<const char*>(&triangle_count), sizeof(triangle_count));

    // Write triangles to STL
    for (const auto& tri : triangles) {
        auto v0 = vertices[tri[0]];
        auto v1 = vertices[tri[1]];
        auto v2 = vertices[tri[2]];

        std::array<double, 3> normal = calculate_normal(v0, v1, v2);

        float normal_f[3] = {static_cast<float>(normal[0]), static_cast<float>(normal[1]), static_cast<float>(normal[2])};
        file.write(reinterpret_cast<const char*>(normal_f), sizeof(normal_f));

        for (int vertex_idx : tri) {
            float vertex_f[3] = {
                static_cast<float>(vertices[vertex_idx][0]),
                static_cast<float>(vertices[vertex_idx][1]),
                static_cast<float>(vertices[vertex_idx][2])
            };
            file.write(reinterpret_cast<const char*>(vertex_f), sizeof(vertex_f));
        }

        uint16_t attribute_count = 0;
        file.write(reinterpret_cast<const char*>(&attribute_count), sizeof(attribute_count));
    }

    file.close();
    return filename;
}

std::string generate_complex_model_stl(const std::string& filename, const MeshGenerationParams& params) {
    std::ofstream file(filename, std::ios::binary);

    // Write STL header
    std::string header = "Complex Model STL - TurboSnail Test";
    header.resize(80, ' ');
    file.write(header.c_str(), 80);

    // Generate complex model (combination of geometric shapes)
    std::vector<std::array<double, 3>> vertices;
    std::vector<std::array<int, 3>> triangles;

    // Base cube
    generate_subdivided_cube(params.base_size, 1, vertices, triangles);

    // Add random protrusions and cavities
    add_random_features(vertices, triangles, params.noise_level, params.feature_count);

    uint32_t triangle_count = static_cast<uint32_t>(triangles.size());
    file.write(reinterpret_cast<const char*>(&triangle_count), sizeof(triangle_count));

    // Write triangles to STL
    for (const auto& tri : triangles) {
        auto v0 = vertices[tri[0]];
        auto v1 = vertices[tri[1]];
        auto v2 = vertices[tri[2]];

        std::array<double, 3> normal = calculate_normal(v0, v1, v2);

        float normal_f[3] = {static_cast<float>(normal[0]), static_cast<float>(normal[1]), static_cast<float>(normal[2])};
        file.write(reinterpret_cast<const char*>(normal_f), sizeof(normal_f));

        for (int vertex_idx : tri) {
            float vertex_f[3] = {
                static_cast<float>(vertices[vertex_idx][0]),
                static_cast<float>(vertices[vertex_idx][1]),
                static_cast<float>(vertices[vertex_idx][2])
            };
            file.write(reinterpret_cast<const char*>(vertex_f), sizeof(vertex_f));
        }

        uint16_t attribute_count = 0;
        file.write(reinterpret_cast<const char*>(&attribute_count), sizeof(attribute_count));
    }

    file.close();
    return filename;
}

// OBJ file generation
std::string generate_cube_obj(const std::string& filename, double size, const MeshGenerationParams& params) {
    std::ofstream file(filename);

    file << "# Cube OBJ file - TurboSnail Test\n";
    file << "# Size: " << size << "mm\n\n";

    std::vector<std::array<double, 3>> vertices;
    std::vector<std::array<int, 3>> triangles;

    generate_subdivided_cube(size, params.subdivisions, vertices, triangles);

    // Write vertices
    file << "# " << vertices.size() << " vertices\n";
    for (const auto& v : vertices) {
        file << "v " << v[0] << " " << v[1] << " " << v[2] << "\n";
    }

    file << "\n# " << triangles.size() << " faces\n";
    // Write faces (OBJ uses 1-based indexing)
    for (const auto& tri : triangles) {
        file << "f " << (tri[0] + 1) << " " << (tri[1] + 1) << " " << (tri[2] + 1) << "\n";
    }

    file.close();
    return filename;
}

std::string generate_benchy_like_obj(const std::string& filename, double scale) {
    std::ofstream file(filename);

    file << "# Benchy-like model - TurboSnail Test\n";
    file << "# Scale: " << scale << "mm\n\n";

    // Simplified Benchy-like shape (boat hull)
    std::vector<std::array<double, 3>> vertices;
    std::vector<std::array<int, 3>> triangles;

    // Generate boat hull shape
    generate_boat_hull(scale, vertices, triangles);

    // Write vertices
    file << "# " << vertices.size() << " vertices\n";
    for (const auto& v : vertices) {
        file << "v " << v[0] << " " << v[1] << " " << v[2] << "\n";
    }

    file << "\n# " << triangles.size() << " faces\n";
    for (const auto& tri : triangles) {
        file << "f " << (tri[0] + 1) << " " << (tri[1] + 1) << " " << (tri[2] + 1) << "\n";
    }

    file.close();
    return filename;
}

// 3MF file generation
std::string generate_cube_3mf(const std::string& filename, double size, const MeshGenerationParams& params) {
    // Create a simple 3MF structure
    std::string content = R"(<?xml version="1.0" encoding="UTF-8"?>
<model xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">
  <metadata name="Creator">TurboSnail Test Generator</metadata>
  <metadata name="Description">Test cube model</metadata>
  <resources>
    <object id="1" type="model">
      <mesh>
        <vertices>
)";

    // Generate cube vertices
    std::vector<std::array<double, 3>> vertices;
    std::vector<std::array<int, 3>> triangles;
    generate_subdivided_cube(size, params.subdivisions, vertices, triangles);

    // Write vertices
    for (const auto& v : vertices) {
        content += "          <vertex x=\"" + std::to_string(v[0]) + "\" y=\"" + std::to_string(v[1]) + "\" z=\"" + std::to_string(v[2]) + "\"/>\n";
    }

    content += R"(        </vertices>
        <triangles>
)";

    // Write triangles
    for (const auto& tri : triangles) {
        content += "          <triangle v1=\"" + std::to_string(tri[0]) + "\" v2=\"" + std::to_string(tri[1]) + "\" v3=\"" + std::to_string(tri[2]) + "\"/>\n";
    }

    content += R"(        </triangles>
      </mesh>
    </object>
  </resources>
  <build>
    <item objectid="1" transform="1 0 0 0 1 0 0 0 1 0 0 0"/>
  </build>
</model>)";

    // 3MF files are actually ZIP archives, but for simplicity we'll write the XML
    // In a real implementation, you'd create a proper 3MF ZIP archive
    std::ofstream file(filename);
    file << content;
    file.close();

    return filename;
}

// PLY file generation
std::string generate_cube_ply(const std::string& filename, double size, const MeshGenerationParams& params) {
    std::ofstream file(filename);

    file << "ply\n";
    file << "format ascii 1.0\n";
    file << "comment TurboSnail Test Cube\n";

    std::vector<std::array<double, 3>> vertices;
    std::vector<std::array<int, 3>> triangles;
    generate_subdivided_cube(size, params.subdivisions, vertices, triangles);

    file << "element vertex " << vertices.size() << "\n";
    file << "property float x\n";
    file << "property float y\n";
    file << "property float z\n";
    file << "element face " << triangles.size() << "\n";
    file << "property list uchar int vertex_indices\n";
    file << "end_header\n";

    // Write vertices
    for (const auto& v : vertices) {
        file << v[0] << " " << v[1] << " " << v[2] << "\n";
    }

    // Write faces
    for (const auto& tri : triangles) {
        file << "3 " << tri[0] << " " << tri[1] << " " << tri[2] << "\n";
    }

    file.close();
    return filename;
}

// Mesh validation utilities
MeshValidationResult validate_mesh_stl(const std::string& filename) {
    MeshValidationResult result;
    result.filename = filename;
    result.is_valid = false;
    result.triangle_count = 0;
    result.vertex_count = 0;
    result.is_manifold = false;
    result.is_closed = false;
    result.has_consistent_normals = false;
    result.volume = 0.0;
    result.surface_area = 0.0;

    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        result.error_message = "Cannot open file";
        return result;
    }

    // Read header
    char header[80];
    file.read(header, 80);

    // Read triangle count
    uint32_t triangle_count;
    file.read(reinterpret_cast<char*>(&triangle_count), sizeof(triangle_count));
    result.triangle_count = triangle_count;

    // Simple validation - check if we can read all triangles
    const size_t expected_size = 80 + sizeof(triangle_count) + triangle_count * (3 * 4 + 9 * 4 + 2);
    file.seekg(0, std::ios::end);
    size_t actual_size = file.tellg();

    if (actual_size != expected_size) {
        result.error_message = "File size doesn't match triangle count";
        return result;
    }

    // For a more detailed validation, you would read all triangles and perform
    // manifold checks, normal consistency checks, etc.

    result.is_valid = true;
    result.vertex_count = triangle_count * 3; // Approximate for STL

    return result;
}

MeshValidationResult validate_mesh_obj(const std::string& filename) {
    MeshValidationResult result;
    result.filename = filename;
    result.is_valid = false;
    result.triangle_count = 0;
    result.vertex_count = 0;

    std::ifstream file(filename);
    if (!file.is_open()) {
        result.error_message = "Cannot open file";
        return result;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.rfind("v ", 0) == 0) {
            result.vertex_count++;
        } else if (line.rfind("f ", 0) == 0) {
            result.triangle_count++;
        }
    }

    if (result.vertex_count >= 3 && result.triangle_count >= 1) {
        result.is_valid = true;
    } else {
        result.error_message = "Invalid OBJ file structure";
    }

    return result;
}

// Mesh statistics
MeshStatistics calculate_mesh_statistics(const std::string& filename) {
    MeshStatistics stats;
    stats.filename = filename;
    stats.triangle_count = 0;
    stats.vertex_count = 0;
    stats.bounding_box_min = {0, 0, 0};
    stats.bounding_box_max = {0, 0, 0};
    stats.volume = 0.0;
    stats.surface_area = 0.0;
    stats.aspect_ratio = 0.0;

    // This would be implemented to read the actual mesh file and calculate statistics
    // For now, return placeholder values
    return stats;
}

// Private helper functions
void generate_subdivided_cube(double size, int subdivisions, std::vector<std::array<double, 3>>& vertices, std::vector<std::array<int, 3>>& triangles) {
    double s = size / 2.0;

    // Base cube vertices
    std::vector<std::array<double, 3>> base_vertices = {
        {-s, -s, -s}, {s, -s, -s}, {s, s, -s}, {-s, s, -s},  // bottom
        {-s, -s, s}, {s, -s, s}, {s, s, s}, {-s, s, s}       // top
    };

    // For now, just use the basic cube without subdivision
    vertices = base_vertices;

    // Basic cube triangles
    triangles = {
        {0, 1, 2}, {0, 2, 3},  // bottom
        {4, 7, 6}, {4, 6, 5},  // top
        {0, 4, 5}, {0, 5, 1},  // front
        {2, 6, 7}, {2, 7, 3},  // back
        {0, 3, 7}, {0, 7, 4},  // left
        {1, 5, 6}, {1, 6, 2}   // right
    };
}

void generate_sphere(double radius, int resolution, std::vector<std::array<double, 3>>& vertices, std::vector<std::array<int, 3>>& triangles) {
    // Simple sphere generation using UV coordinates
    for (int lat = 0; lat <= resolution; ++lat) {
        double theta = lat * M_PI / resolution;
        double sin_theta = std::sin(theta);
        double cos_theta = std::cos(theta);

        for (int lon = 0; lon <= resolution; ++lon) {
            double phi = lon * 2 * M_PI / resolution;
            double sin_phi = std::sin(phi);
            double cos_phi = std::cos(phi);

            double x = radius * sin_theta * cos_phi;
            double y = radius * sin_theta * sin_phi;
            double z = radius * cos_theta;

            vertices.push_back({x, y, z});
        }
    }

    // Generate triangles
    for (int lat = 0; lat < resolution; ++lat) {
        for (int lon = 0; lon < resolution; ++lon) {
            int current = lat * (resolution + 1) + lon;
            int next = current + resolution + 1;

            triangles.push_back({current, next, current + 1});
            triangles.push_back({next, next + 1, current + 1});
        }
    }
}

void generate_boat_hull(double scale, std::vector<std::array<double, 3>>& vertices, std::vector<std::array<int, 3>>& triangles) {
    // Simplified boat hull shape
    double length = scale;
    double width = scale * 0.6;
    double height = scale * 0.4;

    // Basic hull vertices
    vertices = {
        {-length/2, -width/2, 0}, {length/2, -width/2, 0}, {length/2, width/2, 0}, {-length/2, width/2, 0},  // bottom
        {-length/2, -width/2, height}, {length/2, -width/2, height}, {length/2, width/2, height}, {-length/2, width/2, height}  // top
    };

    triangles = {
        {0, 1, 2}, {0, 2, 3},  // bottom
        {4, 7, 6}, {4, 6, 5},  // top
        {0, 4, 5}, {0, 5, 1},  // front
        {2, 6, 7}, {2, 7, 3},  // back
        {0, 3, 7}, {0, 7, 4},  // left
        {1, 5, 6}, {1, 6, 2}   // right
    };
}

void add_random_features(std::vector<std::array<double, 3>>& vertices, std::vector<std::array<int, 3>>& triangles, double noise_level, int feature_count) {
    // Add random displacement to vertices
    for (auto& vertex : vertices) {
        for (int i = 0; i < 3; ++i) {
            vertex[i] += random_double(-noise_level, noise_level);
        }
    }
}

std::array<double, 3> calculate_normal(const std::array<double, 3>& v0, const std::array<double, 3>& v1, const std::array<double, 3>& v2) {
    std::array<double, 3> edge1 = {v1[0] - v0[0], v1[1] - v0[1], v1[2] - v0[2]};
    std::array<double, 3> edge2 = {v2[0] - v0[0], v2[1] - v0[1], v2[2] - v0[2]};

    std::array<double, 3> normal = {
        edge1[1] * edge2[2] - edge1[2] * edge2[1],
        edge1[2] * edge2[0] - edge1[0] * edge2[2],
        edge1[0] * edge2[1] - edge1[1] * edge2[0]
    };

    // Normalize
    double length = std::sqrt(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
    if (length > 0) {
        normal[0] /= length;
        normal[1] /= length;
        normal[2] /= length;
    }

    return normal;
}

double random_double(double min, double max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<double> dist(0.0, 1.0);

    return min + dist(gen) * (max - min);
}

} // namespace testing
} // namespace turbo_snail