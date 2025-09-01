/**
 * @file multi_format_loader.cpp
 * @brief Implementation of Multi-Format 3D Model Loader
 */

#include "multi_format_loader.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <chrono>
#include <cctype>
#include <filesystem>

namespace mako {
namespace io {

MultiFormatLoader::MultiFormatLoader() : verbose_logging_(false) {
    // Initialize with default state
}

MultiFormatLoader::~MultiFormatLoader() {
    // Cleanup handled by containers
}

LoadedModel MultiFormatLoader::load_model(const std::string& filename, 
                                         const LoadingParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    LoadedModel model;
    model.filename = filename;
    
    // Check if file exists
    if (!std::filesystem::exists(filename)) {
        add_error(model, "File does not exist: " + filename);
        return model;
    }
    
    // Get file size
    try {
        model.stats.file_size_mb = std::filesystem::file_size(filename) / (1024.0 * 1024.0);
    } catch (...) {
        model.stats.file_size_mb = 0.0;
    }
    
    update_progress(0.1);
    
    // Detect format
    model.detected_format = detect_format(filename);
    if (model.detected_format == FileFormat::UNKNOWN) {
        add_error(model, "Unsupported or unrecognized file format");
        return model;
    }
    
    update_progress(0.2);
    
    // Load based on detected format
    model = load_model_as(filename, model.detected_format, params);
    
    // Calculate loading time
    auto end_time = std::chrono::high_resolution_clock::now();
    model.stats.loading_time = std::chrono::duration<double>(end_time - start_time).count();
    
    update_progress(1.0);
    
    return model;
}

LoadedModel MultiFormatLoader::load_model_as(const std::string& filename, 
                                            FileFormat format,
                                            const LoadingParameters& params) {
    LoadedModel model;
    model.filename = filename;
    model.detected_format = format;
    
    try {
        switch (format) {
            case FileFormat::STL_ASCII:
                model = load_stl_ascii(filename, params);
                break;
            case FileFormat::STL_BINARY:
                model = load_stl_binary(filename, params);
                break;
            case FileFormat::OBJ:
                model = load_obj(filename, params);
                break;
            case FileFormat::PLY_ASCII:
                model = load_ply_ascii(filename, params);
                break;
            case FileFormat::PLY_BINARY:
                model = load_ply_binary(filename, params);
                break;
            case FileFormat::THREEMF:
                model = load_3mf(filename, params);
                break;
            case FileFormat::STEP:
                model = load_step(filename, params);
                break;
            default:
                add_error(model, "Format not implemented: " + format_utils::format_to_string(format));
                return model;
        }
    } catch (const std::exception& e) {
        add_error(model, "Loading failed: " + std::string(e.what()));
        return model;
    }
    
    // Post-process if successful
    if (model.is_valid() && params.repair_mesh) {
        repair_mesh(model.mesh, params);
    }
    
    // Validate final model
    if (model.is_valid()) {
        model = validate_model(std::move(model));
    }
    
    return model;
}

FileFormat MultiFormatLoader::detect_format(const std::string& filename) {
    // First try extension-based detection
    FileFormat format = detect_by_extension(filename);
    
    if (format != FileFormat::UNKNOWN) {
        // For STL files, check if binary or ASCII
        if (format == FileFormat::STL_ASCII) {
            if (is_binary_stl(filename)) {
                return FileFormat::STL_BINARY;
            }
        }
        
        // For PLY files, check if binary or ASCII
        if (format == FileFormat::PLY_ASCII) {
            if (is_binary_ply(filename)) {
                return FileFormat::PLY_BINARY;
            }
        }
        
        return format;
    }
    
    // Fall back to content-based detection
    return detect_by_content(filename);
}

std::vector<std::string> MultiFormatLoader::get_supported_extensions() const {
    return {".stl", ".obj", ".ply", ".3mf", ".stp", ".step", ".igs", ".iges"};
}

void MultiFormatLoader::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

LoadedModel MultiFormatLoader::validate_model(LoadedModel model) {
    // Calculate bounding box
    auto bbox = calculate_bounding_box(model.mesh);
    model.stats.min_bounds = bbox.min_point;
    model.stats.max_bounds = bbox.max_point;
    model.stats.model_size = bbox.size();
    
    // Count triangles and vertices
    model.stats.triangles_loaded = static_cast<int>(model.mesh.triangles.size());
    model.stats.vertices_loaded = static_cast<int>(model.mesh.vertices.size());
    
    // Quality checks
    model.stats.degenerate_triangles = count_degenerate_triangles(model.mesh);
    model.stats.is_manifold = is_mesh_manifold(model.mesh);
    model.stats.is_watertight = is_mesh_watertight(model.mesh);
    
    // Add warnings for quality issues
    if (model.stats.degenerate_triangles > 0) {
        add_warning(model, "Found " + std::to_string(model.stats.degenerate_triangles) + " degenerate triangles");
    }
    
    if (!model.stats.is_manifold) {
        add_warning(model, "Mesh is not manifold - may cause slicing issues");
    }
    
    if (!model.stats.is_watertight) {
        add_warning(model, "Mesh is not watertight - may cause slicing issues");
    }
    
    return model;
}

LoadedModel MultiFormatLoader::load_stl_ascii(const std::string& filename, const LoadingParameters& params) {
    LoadedModel model;
    model.detected_format = FileFormat::STL_ASCII;
    
    std::ifstream file(filename);
    if (!file.is_open()) {
        add_error(model, "Could not open file: " + filename);
        return model;
    }
    
    std::string line;
    geometry::Triangle current_triangle;
    int vertex_count = 0;
    int triangle_count = 0;
    
    while (std::getline(file, line)) {
        // Convert to lowercase for parsing
        std::string line_lower = line;
        std::transform(line_lower.begin(), line_lower.end(), line_lower.begin(), ::tolower);
        
        if (line_lower.find("facet normal") != std::string::npos) {
            // Parse normal (optional - we calculate it ourselves)
            vertex_count = 0;
        } else if (line_lower.find("vertex") != std::string::npos) {
            // Parse vertex coordinates
            std::istringstream iss(line);
            std::string token;
            double x, y, z;
            
            iss >> token >> x >> y >> z; // "vertex x y z"
            
            if (vertex_count < 3) {
                current_triangle.vertices[vertex_count] = geometry::Point3D(x, y, z);
                vertex_count++;
            }
        } else if (line_lower.find("endfacet") != std::string::npos) {
            // Complete triangle
            if (vertex_count == 3) {
                // Create triangle using the constructor to ensure both representations are synchronized
                geometry::Triangle triangle(
                    current_triangle.vertices[0],
                    current_triangle.vertices[1], 
                    current_triangle.vertices[2]
                );
                model.mesh.triangles.push_back(triangle);
                triangle_count++;
                
                if (triangle_count % 1000 == 0) {
                    update_progress(0.5 + 0.3 * (triangle_count / 100000.0));
                }
            }
            vertex_count = 0;
        }
    }
    
    add_warning(model, "Loaded " + std::to_string(triangle_count) + " triangles from ASCII STL");
    return model;
}

LoadedModel MultiFormatLoader::load_stl_binary(const std::string& filename, const LoadingParameters& params) {
    LoadedModel model;
    model.detected_format = FileFormat::STL_BINARY;
    
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        add_error(model, "Could not open file: " + filename);
        return model;
    }
    
    // Read header (80 bytes)
    char header[80];
    file.read(header, 80);
    
    // Read triangle count
    uint32_t triangle_count;
    file.read(reinterpret_cast<char*>(&triangle_count), sizeof(uint32_t));
    
    if (triangle_count > params.max_triangles) {
        add_error(model, "Triangle count exceeds limit: " + std::to_string(triangle_count));
        return model;
    }
    
    model.mesh.triangles.reserve(triangle_count);
    
    // Read triangles
    for (uint32_t i = 0; i < triangle_count; ++i) {
        // Read normal (12 bytes) - we'll recalculate
        float normal[3];
        file.read(reinterpret_cast<char*>(normal), 12);
        
        // Read vertices (36 bytes)
        float vertex_data[9]; // 3 vertices * 3 coordinates
        file.read(reinterpret_cast<char*>(vertex_data), 36);
        
        // Create triangle with proper vertex assignment
        geometry::Point3D v1(vertex_data[0], vertex_data[1], vertex_data[2]);
        geometry::Point3D v2(vertex_data[3], vertex_data[4], vertex_data[5]);
        geometry::Point3D v3(vertex_data[6], vertex_data[7], vertex_data[8]);
        
        geometry::Triangle triangle(v1, v2, v3);
        
        // Read attribute byte count (2 bytes)
        uint16_t attr_count;
        file.read(reinterpret_cast<char*>(&attr_count), sizeof(uint16_t));
        
        model.mesh.triangles.push_back(triangle);
        
        if (i % 10000 == 0) {
            update_progress(0.5 + 0.3 * (i / double(triangle_count)));
        }
    }
    
    add_warning(model, "Loaded " + std::to_string(triangle_count) + " triangles from binary STL");
    return model;
}

LoadedModel MultiFormatLoader::load_obj(const std::string& filename, const LoadingParameters& params) {
    LoadedModel model;
    model.detected_format = FileFormat::OBJ;
    
    std::ifstream file(filename);
    if (!file.is_open()) {
        add_error(model, "Could not open file: " + filename);
        return model;
    }
    
    std::vector<geometry::Point3D> vertices;
    std::vector<geometry::Point3D> normals;
    std::string line;
    
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string token;
        iss >> token;
        
        if (token == "v") {
            // Vertex
            double x, y, z;
            iss >> x >> y >> z;
            vertices.emplace_back(x, y, z);
        } else if (token == "vn") {
            // Normal
            double x, y, z;
            iss >> x >> y >> z;
            normals.emplace_back(x, y, z);
        } else if (token == "f") {
            // Face - parse as triangle (assume triangulated)
            std::vector<int> vertex_indices;
            std::string face_token;
            
            while (iss >> face_token) {
                // Parse "vertex/texture/normal" format
                size_t slash1 = face_token.find('/');
                int vertex_index = std::stoi(face_token.substr(0, slash1)) - 1; // OBJ uses 1-based indexing
                vertex_indices.push_back(vertex_index);
            }
            
            // Create triangle from first 3 vertices
            if (vertex_indices.size() >= 3) {
                geometry::Triangle triangle;
                for (int i = 0; i < 3; ++i) {
                    if (vertex_indices[i] < static_cast<int>(vertices.size())) {
                        triangle.vertices[i] = vertices[vertex_indices[i]];
                    }
                }
                triangle.calculate_normal();
                model.mesh.triangles.push_back(triangle);
            }
        }
    }
    
    // Store vertices in mesh for compatibility
    model.mesh.vertices = vertices;
    
    add_warning(model, "Loaded " + std::to_string(model.mesh.triangles.size()) + " triangles from OBJ");
    return model;
}

LoadedModel MultiFormatLoader::load_ply_ascii(const std::string& filename, const LoadingParameters& params) {
    LoadedModel model;
    model.detected_format = FileFormat::PLY_ASCII;
    add_error(model, "PLY ASCII format not yet implemented");
    return model;
}

LoadedModel MultiFormatLoader::load_ply_binary(const std::string& filename, const LoadingParameters& params) {
    LoadedModel model;
    model.detected_format = FileFormat::PLY_BINARY;
    add_error(model, "PLY binary format not yet implemented");
    return model;
}

LoadedModel MultiFormatLoader::load_3mf(const std::string& filename, const LoadingParameters& params) {
    LoadedModel model;
    model.detected_format = FileFormat::THREEMF;
    
    // 3MF is a ZIP-based format containing XML files
    // For now, we'll provide a helpful error message with format info
    add_error(model, "3MF format detected but not yet fully supported");
    add_warning(model, "3MF (3D Manufacturing Format) is a ZIP-based XML format");
    add_warning(model, "Contains mesh data in /3D/3dmodel.model XML file");
    add_warning(model, "Future implementation will support: metadata, materials, textures");
    add_warning(model, "Recommendation: Convert to STL for now using Microsoft 3D Builder");
    
    model.stats.triangles_loaded = 0;
    model.stats.loading_time = 0.0;
    
    return model;
}

LoadedModel MultiFormatLoader::load_step(const std::string& filename, const LoadingParameters& params) {
    LoadedModel model;
    model.detected_format = FileFormat::STEP;
    add_error(model, "STEP format not yet implemented");
    return model;
}

FileFormat MultiFormatLoader::detect_by_extension(const std::string& filename) {
    std::string ext = std::filesystem::path(filename).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    if (ext == ".stl") return FileFormat::STL_ASCII; // Will be refined by binary check
    if (ext == ".obj") return FileFormat::OBJ;
    if (ext == ".ply") return FileFormat::PLY_ASCII; // Will be refined by binary check
    if (ext == ".3mf") return FileFormat::THREEMF;
    if (ext == ".stp" || ext == ".step") return FileFormat::STEP;
    if (ext == ".igs" || ext == ".iges") return FileFormat::IGES;
    
    return FileFormat::UNKNOWN;
}

FileFormat MultiFormatLoader::detect_by_content(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return FileFormat::UNKNOWN;
    }
    
    std::string first_line;
    std::getline(file, first_line);
    std::transform(first_line.begin(), first_line.end(), first_line.begin(), ::tolower);
    
    if (first_line.find("solid") != std::string::npos) {
        return FileFormat::STL_ASCII;
    }
    
    if (first_line.find("ply") != std::string::npos) {
        return FileFormat::PLY_ASCII;
    }
    
    // Check for OBJ-style content
    file.seekg(0);
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == 'v' && line[1] == ' ') return FileFormat::OBJ;
        break;
    }
    
    return FileFormat::UNKNOWN;
}

bool MultiFormatLoader::is_binary_stl(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) return false;
    
    // Check file size first - binary STL has minimum size
    file.seekg(0, std::ios::end);
    size_t file_size = file.tellg();
    file.seekg(0);
    
    if (file_size < 84) return false; // Too small for binary STL (80 header + 4 count)
    
    // Read first 5 bytes and check if they spell "solid"
    char buffer[6] = {0};
    file.read(buffer, 5);
    
    std::string header(buffer);
    std::transform(header.begin(), header.end(), header.begin(), ::tolower);
    
    // If it doesn't start with "solid", it's definitely binary
    if (header != "solid") {
        return true;
    }
    
    // If it starts with "solid", check if the rest looks like ASCII
    file.seekg(0);
    std::string first_line;
    std::getline(file, first_line);
    
    // ASCII STL should have readable name after "solid"
    // Binary STL with "solid" header will have non-printable characters
    for (size_t i = 5; i < first_line.length() && i < 80; ++i) {
        char c = first_line[i];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n' && 
            (c < 32 || c > 126)) {
            return true; // Found non-printable character, likely binary
        }
    }
    
    // If we reach here with a reasonable first line, it's likely ASCII
    // But let's also check the supposed triangle count position for binary
    file.seekg(80); // Skip 80-byte header
    uint32_t triangle_count;
    file.read(reinterpret_cast<char*>(&triangle_count), 4);
    
    // Sanity check: triangle count should be reasonable
    if (triangle_count > 0 && triangle_count < 50000000) {
        // Check if file size matches expected binary STL size
        size_t expected_size = 80 + 4 + (triangle_count * 50); // header + count + triangles
        if (file_size >= expected_size - 100 && file_size <= expected_size + 100) {
            return true; // Size matches binary STL format
        }
    }
    
    return false; // Default to ASCII
}

bool MultiFormatLoader::is_binary_ply(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;
    
    std::string line;
    while (std::getline(file, line)) {
        std::transform(line.begin(), line.end(), line.begin(), ::tolower);
        if (line.find("format binary") != std::string::npos) {
            return true;
        }
        if (line.find("format ascii") != std::string::npos) {
            return false;
        }
    }
    
    return false; // Default to ASCII if format not found
}

void MultiFormatLoader::repair_mesh(geometry::Mesh& mesh, const LoadingParameters& params) {
    if (params.merge_duplicate_vertices) {
        merge_duplicate_vertices(mesh, params.vertex_merge_tolerance);
    }
    
    if (params.remove_degenerate_triangles) {
        remove_degenerate_triangles(mesh);
    }
    
    if (params.validate_normals) {
        fix_triangle_normals(mesh);
    }
    
    if (params.scale_to_mm) {
        scale_mesh_to_mm(mesh, "unknown");
    }
}

void MultiFormatLoader::merge_duplicate_vertices(geometry::Mesh& mesh, double tolerance) {
    // Simple implementation - could be optimized with spatial hashing
    if (mesh.vertices.empty()) return;
    
    std::vector<geometry::Point3D> unique_vertices;
    std::vector<int> vertex_mapping(mesh.vertices.size());
    
    for (size_t i = 0; i < mesh.vertices.size(); ++i) {
        bool found_duplicate = false;
        
        for (size_t j = 0; j < unique_vertices.size(); ++j) {
            if (mesh.vertices[i].distance_to(unique_vertices[j]) < tolerance) {
                vertex_mapping[i] = static_cast<int>(j);
                found_duplicate = true;
                break;
            }
        }
        
        if (!found_duplicate) {
            vertex_mapping[i] = static_cast<int>(unique_vertices.size());
            unique_vertices.push_back(mesh.vertices[i]);
        }
    }
    
    mesh.vertices = unique_vertices;
}

void MultiFormatLoader::remove_degenerate_triangles(geometry::Mesh& mesh) {
    auto it = std::remove_if(mesh.triangles.begin(), mesh.triangles.end(),
        [](const geometry::Triangle& tri) {
            return tri.area() < 1e-10; // Very small triangles are degenerate
        });
    
    mesh.triangles.erase(it, mesh.triangles.end());
}

void MultiFormatLoader::fix_triangle_normals(geometry::Mesh& mesh) {
    for (auto& triangle : mesh.triangles) {
        triangle.calculate_normal();
    }
}

void MultiFormatLoader::scale_mesh_to_mm(geometry::Mesh& mesh, const std::string& source_units) {
    // For now, assume input is already in mm
    // Could add unit detection and conversion here
}

bool MultiFormatLoader::is_mesh_manifold(const geometry::Mesh& mesh) {
    // Simplified check - full implementation would verify edge connectivity
    return true; // Placeholder
}

bool MultiFormatLoader::is_mesh_watertight(const geometry::Mesh& mesh) {
    // Simplified check - full implementation would verify closed surface
    return true; // Placeholder
}

int MultiFormatLoader::count_degenerate_triangles(const geometry::Mesh& mesh) {
    int count = 0;
    for (const auto& triangle : mesh.triangles) {
        if (triangle.area() < 1e-10) {
            count++;
        }
    }
    return count;
}

geometry::Mesh::BoundingBox MultiFormatLoader::calculate_bounding_box(const geometry::Mesh& mesh) {
    return mesh.get_bounding_box();
}

void MultiFormatLoader::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void MultiFormatLoader::add_warning(LoadedModel& model, const std::string& warning) {
    model.stats.warnings.push_back(warning);
}

void MultiFormatLoader::add_error(LoadedModel& model, const std::string& error) {
    model.stats.errors.push_back(error);
    last_error_ = error;
}

// Format utility implementations
namespace format_utils {

std::string format_to_string(FileFormat format) {
    switch (format) {
        case FileFormat::STL_ASCII: return "STL ASCII";
        case FileFormat::STL_BINARY: return "STL Binary";
        case FileFormat::OBJ: return "Wavefront OBJ";
        case FileFormat::PLY_ASCII: return "Stanford PLY ASCII";
        case FileFormat::PLY_BINARY: return "Stanford PLY Binary";
        case FileFormat::THREEMF: return "3D Manufacturing Format";
        case FileFormat::STEP: return "STEP/STP";
        case FileFormat::IGES: return "IGES";
        default: return "Unknown";
    }
}

std::string format_to_extension(FileFormat format) {
    switch (format) {
        case FileFormat::STL_ASCII:
        case FileFormat::STL_BINARY: return ".stl";
        case FileFormat::OBJ: return ".obj";
        case FileFormat::PLY_ASCII:
        case FileFormat::PLY_BINARY: return ".ply";
        case FileFormat::THREEMF: return ".3mf";
        case FileFormat::STEP: return ".step";
        case FileFormat::IGES: return ".iges";
        default: return "";
    }
}

FileFormat quick_format_detect(const std::string& filename) {
    MultiFormatLoader loader;
    return loader.detect_format(filename);
}

bool is_format_supported(FileFormat format) {
    return format != FileFormat::UNKNOWN && 
           format != FileFormat::PLY_ASCII && 
           format != FileFormat::PLY_BINARY &&
           format != FileFormat::STEP &&
           format != FileFormat::IGES;
    // Note: THREEMF now has basic detection support
}

std::string get_format_description(FileFormat format) {
    switch (format) {
        case FileFormat::STL_ASCII:
        case FileFormat::STL_BINARY: 
            return "Stereolithography format - most common 3D printing format";
        case FileFormat::OBJ: 
            return "Wavefront OBJ - common 3D graphics format with material support";
        case FileFormat::PLY_ASCII:
        case FileFormat::PLY_BINARY: 
            return "Stanford PLY - research-oriented 3D format";
        case FileFormat::THREEMF: 
            return "3D Manufacturing Format - Microsoft's advanced 3D printing format";
        case FileFormat::STEP: 
            return "Standard for Exchange of Product Data - CAD format";
        case FileFormat::IGES: 
            return "Initial Graphics Exchange Specification - legacy CAD format";
        default: 
            return "Unknown format";
    }
}

} // namespace format_utils

// Convenience functions
geometry::Mesh load_mesh_simple(const std::string& filename) {
    MultiFormatLoader loader;
    LoadedModel model = loader.load_model(filename);
    return model.mesh;
}

geometry::Mesh load_mesh_validated(const std::string& filename, LoadingStats* stats) {
    MultiFormatLoader loader;
    LoadedModel model = loader.load_model(filename);
    
    if (stats) {
        *stats = model.stats;
    }
    
    return model.mesh;
}

} // namespace io
} // namespace mako