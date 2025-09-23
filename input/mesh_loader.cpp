/**
 * @file mesh_loader.cpp
 * @brief Unified Mesh Loader Implementation
 */

#include "mesh_loader.hpp"
#include <fstream>
#include <sstream>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <algorithm>
#include <cctype>

namespace turbo_snail {
namespace io {

// STL Parser implementation
class MeshLoader::StlParser {
public:
    LoadResult parse(const std::string& filename) {
        LoadResult result;
        auto start_time = std::chrono::high_resolution_clock::now();

        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            add_error(result.stats, "Cannot open STL file: " + filename);
            return result;
        }

        // Read header to determine if binary or ASCII
        char header[80];
        file.read(header, 80);

        // Check if it's binary (look for "solid" in ASCII STL)
        bool is_binary = true;
        if (strncmp(header, "solid", 5) == 0) {
            // Might be ASCII - check further
            char next_chars[5];
            file.read(next_chars, 5);
            std::string check(next_chars, 5);
            if (check.find("face") != std::string::npos) {
                is_binary = false;
            }
            file.seekg(0); // Reset to beginning
        } else {
            file.seekg(80); // Skip header for binary
        }

        if (is_binary) {
            parse_binary_stl(file, result);
        } else {
            parse_ascii_stl(file, result);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        result.stats.loading_time = std::chrono::duration<double>(end_time - start_time).count();
        result.stats.file_size_mb = std::filesystem::file_size(filename) / (1024.0 * 1024.0);
        result.stats.is_valid = !result.mesh.triangles.empty();

        return result;
    }

private:
    void parse_binary_stl(std::ifstream& file, LoadResult& result) {
        uint32_t triangle_count;
        file.read(reinterpret_cast<char*>(&triangle_count), sizeof(triangle_count));

        result.mesh.triangles.reserve(triangle_count);

        for (uint32_t i = 0; i < triangle_count; ++i) {
            geometry::Mesh::Triangle triangle;

            // Skip normal vector (we'll calculate it)
            float normal[3];
            file.read(reinterpret_cast<char*>(normal), sizeof(normal));

            // Read vertices
            file.read(reinterpret_cast<char*>(&triangle.v0.position.x), sizeof(float));
            file.read(reinterpret_cast<char*>(&triangle.v0.position.y), sizeof(float));
            file.read(reinterpret_cast<char*>(&triangle.v0.position.z), sizeof(float));

            file.read(reinterpret_cast<char*>(&triangle.v1.position.x), sizeof(float));
            file.read(reinterpret_cast<char*>(&triangle.v1.position.y), sizeof(float));
            file.read(reinterpret_cast<char*>(&triangle.v1.position.z), sizeof(float));

            file.read(reinterpret_cast<char*>(&triangle.v2.position.x), sizeof(float));
            file.read(reinterpret_cast<char*>(&triangle.v2.position.y), sizeof(float));
            file.read(reinterpret_cast<char*>(&triangle.v2.position.z), sizeof(float));

            // Skip attribute byte count
            uint16_t attribute_count;
            file.read(reinterpret_cast<char*>(&attribute_count), sizeof(attribute_count));

            // Calculate normal
            auto edge1 = triangle.v1.position - triangle.v0.position;
            auto edge2 = triangle.v2.position - triangle.v0.position;
            // Manual cross product
                geometry::Point3D cross;
                cross.x = edge1.y * edge2.z - edge1.z * edge2.y;
                cross.y = edge1.z * edge2.x - edge1.x * edge2.z;
                cross.z = edge1.x * edge2.y - edge1.y * edge2.x;

                triangle.v0.normal = triangle.v1.normal = triangle.v2.normal = cross.normalized();

            result.mesh.triangles.push_back(triangle);
        }

        result.stats.triangles_loaded = triangle_count;
        result.stats.vertices_loaded = triangle_count * 3;
    }

    void parse_ascii_stl(std::ifstream& file, LoadResult& result) {
        std::string line;
        std::vector<geometry::Point3D> vertices;
        geometry::Point3D normal;

        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string token;
            iss >> token;

            if (token == "facet") {
                iss >> token; // "normal"
                iss >> normal.x >> normal.y >> normal.z;
            } else if (token == "vertex") {
                geometry::Point3D vertex;
                iss >> vertex.x >> vertex.y >> vertex.z;
                vertices.push_back(vertex);
            } else if (token == "endfacet") {
                if (vertices.size() == 3) {
                    geometry::Mesh::Triangle triangle;
                    triangle.v0.position = vertices[0];
                    triangle.v1.position = vertices[1];
                    triangle.v2.position = vertices[2];
                    triangle.v0.normal = triangle.v1.normal = triangle.v2.normal = normal;
                    result.mesh.triangles.push_back(triangle);
                }
                vertices.clear();
            }
        }

        result.stats.triangles_loaded = result.mesh.triangles.size();
        result.stats.vertices_loaded = result.stats.triangles_loaded * 3;
    }
};

// OBJ Parser implementation
class MeshLoader::ObjParser {
public:
    LoadResult parse(const std::string& filename) {
        LoadResult result;
        auto start_time = std::chrono::high_resolution_clock::now();

        std::ifstream file(filename);
        if (!file.is_open()) {
            add_error(result.stats, "Cannot open OBJ file: " + filename);
            return result;
        }

        std::vector<geometry::Point3D> vertices;
        std::vector<geometry::Point3D> normals;
        std::vector<std::vector<int>> faces;

        std::string line;
        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string token;
            iss >> token;

            if (token == "v") {
                geometry::Point3D vertex;
                iss >> vertex.x >> vertex.y >> vertex.z;
                vertices.push_back(vertex);
            } else if (token == "vn") {
                geometry::Point3D normal;
                iss >> normal.x >> normal.y >> normal.z;
                normals.push_back(normal);
            } else if (token == "f") {
                std::vector<int> face_indices;
                std::string face_data;
                while (iss >> face_data) {
                    // Parse vertex/texture/normal indices
                    size_t slash_pos = face_data.find('/');
                    int vertex_index = std::stoi(face_data.substr(0, slash_pos)) - 1;
                    face_indices.push_back(vertex_index);
                }
                faces.push_back(face_indices);
            }
        }

        // Convert faces to triangles
        for (const auto& face : faces) {
            if (face.size() >= 3) {
                // Triangulate (simple fan triangulation)
                for (size_t i = 1; i < face.size() - 1; ++i) {
                    geometry::Mesh::Triangle triangle;
                    triangle.v0.position = vertices[face[0]];
                    triangle.v1.position = vertices[face[i]];
                    triangle.v2.position = vertices[face[i + 1]];

                    // Calculate normal
                    auto edge1 = triangle.v1.position - triangle.v0.position;
                    auto edge2 = triangle.v2.position - triangle.v0.position;

                    // Manual cross product
                    geometry::Point3D cross;
                    cross.x = edge1.y * edge2.z - edge1.z * edge2.y;
                    cross.y = edge1.z * edge2.x - edge1.x * edge2.z;
                    cross.z = edge1.x * edge2.y - edge1.y * edge2.x;

                    triangle.v0.normal = triangle.v1.normal = triangle.v2.normal = cross.normalized();

                    result.mesh.triangles.push_back(triangle);
                }
            }
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        result.stats.loading_time = std::chrono::duration<double>(end_time - start_time).count();
        result.stats.file_size_mb = std::filesystem::file_size(filename) / (1024.0 * 1024.0);
        result.stats.triangles_loaded = result.mesh.triangles.size();
        result.stats.vertices_loaded = result.stats.triangles_loaded * 3;
        result.stats.is_valid = !result.mesh.triangles.empty();

        return result;
    }
};

// 3MF Parser implementation (simplified)
class MeshLoader::Mf3Parser {
public:
    LoadResult parse(const std::string& filename) {
        LoadResult result;
        add_error(result.stats, "3MF format not yet implemented in unified loader");
        return result;
    }
};

// PLY Parser implementation (simplified)
class MeshLoader::PlyParser {
public:
    LoadResult parse(const std::string& filename) {
        LoadResult result;
        add_error(result.stats, "PLY format not yet implemented in unified loader");
        return result;
    }
};

// STEP Parser implementation (simplified)
class MeshLoader::StepParser {
public:
    LoadResult parse(const std::string& filename) {
        LoadResult result;
        add_error(result.stats, "STEP format not yet implemented in unified loader");
        return result;
    }
};

// Main MeshLoader implementation
MeshLoader::MeshLoader() {
    m_stlParser = std::make_unique<StlParser>();
    m_objParser = std::make_unique<ObjParser>();
    m_3mfParser = std::make_unique<Mf3Parser>();
    m_plyParser = std::make_unique<PlyParser>();
    m_stepParser = std::make_unique<StepParser>();
}

MeshLoader::~MeshLoader() = default;

LoadResult MeshLoader::load_model(const std::string& filename) {
    std::string extension = get_file_extension(filename);

    // Convert to lowercase for case-insensitive comparison
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c){ return std::tolower(c); });

    if (extension == "stl") {
        return load_stl(filename);
    } else if (extension == "obj") {
        return load_obj(filename);
    } else if (extension == "3mf") {
        return load_3mf(filename);
    } else if (extension == "ply") {
        return load_ply(filename);
    } else if (extension == "step" || extension == "stp") {
        return load_step(filename);
    } else {
        LoadResult result;
        add_error(result.stats, "Unsupported file format: " + extension);
        return result;
    }
}

LoadResult MeshLoader::load_stl(const std::string& filename) {
    return m_stlParser->parse(filename);
}

LoadResult MeshLoader::load_obj(const std::string& filename) {
    return m_objParser->parse(filename);
}

LoadResult MeshLoader::load_3mf(const std::string& filename) {
    return m_3mfParser->parse(filename);
}

LoadResult MeshLoader::load_ply(const std::string& filename) {
    return m_plyParser->parse(filename);
}

LoadResult MeshLoader::load_step(const std::string& filename) {
    return m_stepParser->parse(filename);
}

std::string MeshLoader::get_file_extension(const std::string& filename) {
    size_t dot_pos = filename.find_last_of('.');
    if (dot_pos != std::string::npos) {
        return filename.substr(dot_pos + 1);
    }
    return "";
}

bool MeshLoader::is_supported_format(const std::string& extension) {
    std::string ext_lower = extension;
    std::transform(ext_lower.begin(), ext_lower.end(), ext_lower.begin(),
                   [](unsigned char c){ return std::tolower(c); });

    return ext_lower == "stl" || ext_lower == "obj" || ext_lower == "3mf" ||
           ext_lower == "ply" || ext_lower == "step" || ext_lower == "stp";
}

void MeshLoader::add_error(LoadStats& stats, const std::string& error) {
    stats.errors.push_back(error);
}

void MeshLoader::reset_stats(LoadStats& stats) {
    stats = LoadStats();
}

} // namespace io
} // namespace turbo_snail