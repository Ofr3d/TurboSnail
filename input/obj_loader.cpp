/**
 * @file obj_loader.cpp
 * @brief Implementation of enhanced OBJ file loader
 */

#include "obj_loader.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <fstream>
#include <filesystem>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <unordered_set>
#include <map>

namespace turbo_snail {
namespace io {

ObjLoader::ObjLoader() : last_stats_{} {
    utils::Logger::instance().debug("OBJ Loader initialized");
}

ObjLoader::~ObjLoader() {
    utils::Logger::instance().debug("OBJ Loader destroyed");
}

std::pair<Mesh, ObjLoadStats> ObjLoader::load_file(const std::string& filename,
                                                   const ObjLoadParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    last_stats_ = ObjLoadStats{};
    load_start_time_ = start_time;
    materials_.clear();

    try {
        // Check file existence and size
        if (!std::filesystem::exists(filename)) {
            add_error(last_stats_, "File not found: " + filename);
            return {Mesh{}, last_stats_};
        }

        // Get file size
        auto file_size = std::filesystem::file_size(filename);
        last_stats_.input_file_size = file_size;
        last_stats_.file_size_mb = file_size / (1024.0 * 1024.0);

        utils::Logger::instance().info("📥 Loading OBJ file: " + filename +
                                      " (" + std::to_string(last_stats_.file_size_mb, 1) + " MB)");

        // Open file stream
        std::ifstream file(filename);
        if (!file.is_open()) {
            add_error(last_stats_, "Cannot open OBJ file: " + filename);
            return {Mesh{}, last_stats_};
        }

        return load_obj_from_stream(file, filename, params);

    } catch (const std::exception& e) {
        add_error(last_stats_, "Exception during OBJ loading: " + std::string(e.what()));
        utils::Logger::instance().error("OBJ loading failed: {}", e.what());
        return {Mesh{}, last_stats_};
    }
}

std::pair<Mesh, ObjLoadStats> ObjLoader::load_from_memory(const uint8_t* data, size_t size,
                                                         const ObjLoadParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    last_stats_ = ObjLoadStats{};
    load_start_time_ = start_time;
    materials_.clear();

    try {
        if (!data || size == 0) {
            add_error(last_stats_, "Invalid memory buffer for OBJ loading");
            return {Mesh{}, last_stats_};
        }

        last_stats_.input_file_size = size;
        last_stats_.file_size_mb = size / (1024.0 * 1024.0);

        // Create string stream from memory
        std::string content(reinterpret_cast<const char*>(data), size);
        std::istringstream stream(content);

        utils::Logger::instance().info("📥 Loading OBJ from memory: " +
                                      std::to_string(last_stats_.file_size_mb, 1) + " MB");

        return load_obj_from_stream(stream, "memory buffer", params);

    } catch (const std::exception& e) {
        add_error(last_stats_, "Exception during memory OBJ loading: " + std::string(e.what()));
        return {Mesh{}, last_stats_};
    }
}

std::pair<Mesh, ObjLoadStats> ObjLoader::load_obj_from_stream(std::istream& stream,
                                                               const std::string& source_name,
                                                               const ObjLoadParameters& params) {
    Mesh mesh;
    auto validation_start = std::chrono::high_resolution_clock::now();

    // Parse OBJ file
    std::vector<Point3D> vertices;
    std::vector<Point3D> normals;
    std::vector<Point2D> texture_coords;
    std::vector<Face> faces;

    // Reserve initial capacity
    vertices.reserve(params.initial_vertex_capacity);
    faces.reserve(params.initial_face_capacity);

    // Current state
    std::string current_material;
    std::string current_group;
    std::string current_object;

    std::string line;
    size_t line_number = 0;

    update_progress(0.0, "Parsing OBJ file");

    while (std::getline(stream, line)) {
        line_number++;
        line = trim_string(line);

        // Skip empty lines and comments
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::istringstream iss(line);
        std::string command;
        iss >> command;

        try {
            if (command == "v") {
                // Vertex
                if (!parse_vertex(line, vertices, last_stats_)) {
                    add_warning(last_stats_, "Invalid vertex at line " + std::to_string(line_number));
                }
            } else if (command == "vn") {
                // Vertex normal
                if (params.load_normals && !parse_normal(line, normals, last_stats_)) {
                    add_warning(last_stats_, "Invalid normal at line " + std::to_string(line_number));
                }
            } else if (command == "vt") {
                // Texture coordinate
                if (params.load_texture_coordinates && !parse_texture_coord(line, texture_coords, last_stats_)) {
                    add_warning(last_stats_, "Invalid texture coordinate at line " + std::to_string(line_number));
                }
            } else if (command == "f") {
                // Face
                if (!parse_face(line, faces, current_material, current_group, current_object, last_stats_)) {
                    add_warning(last_stats_, "Invalid face at line " + std::to_string(line_number));
                }
            } else if (command == "mtllib" && params.load_materials) {
                // Material library
                std::string mtl_filename;
                iss >> mtl_filename;
                if (!mtl_filename.empty()) {
                    // Resolve relative path
                    std::filesystem::path source_path(source_name);
                    std::filesystem::path mtl_path = source_path.parent_path() / mtl_filename;
                    parse_material_library(mtl_path.string(), materials_);
                }
            } else if (command == "usemtl") {
                // Use material
                iss >> current_material;
            } else if (command == "g" && params.load_groups) {
                // Group
                iss >> current_group;
                last_stats_.material_groups++;
            } else if (command == "o" && params.load_objects) {
                // Object
                iss >> current_object;
                last_stats_.object_groups++;
            }
            // Ignore other commands (s, vp, etc.) for 3D printing purposes

            // Progress reporting
            if (params.enable_progress_reporting && line_number % params.progress_update_interval == 0) {
                double progress = std::min(line_number / 10000.0, 0.8);
                update_progress(progress, "Parsing OBJ lines");
            }

        } catch (const std::exception& e) {
            add_warning(last_stats_, "Error parsing line " + std::to_string(line_number) + ": " + e.what());
        }
    }

    last_stats_.total_vertices = vertices.size();
    last_stats_.total_faces = faces.size();
    last_stats_.materials_loaded = materials_.size();
    last_stats_.texture_coordinates_loaded = texture_coords.size();
    last_stats_.normals_loaded = normals.size();

    utils::Logger::instance().info("📊 OBJ parsed: {} vertices, {} faces, {} materials",
                                  vertices.size(), faces.size(), materials_.size());

    update_progress(0.8, "Triangulating faces");

    // Convert faces to triangles
    std::vector<Triangle> triangles;
    for (const auto& face : faces) {
        auto face_triangles = triangulate_face(face, vertices, normals, texture_coords, last_stats_);
        triangles.insert(triangles.end(), face_triangles.begin(), face_triangles.end());

        // Progress reporting
        if (params.enable_progress_reporting && triangles.size() % params.progress_update_interval == 0) {
            double progress = 0.8 + (triangles.size() / std::max(faces.size(), size_t(1))) * 0.1;
            update_progress(progress, "Triangulating faces");
        }
    }

    last_stats_.total_triangles = triangles.size();

    // Validate and filter triangles
    if (params.validation_level >= ObjLoadParameters::ValidationLevel::BASIC) {
        auto new_end = std::remove_if(triangles.begin(), triangles.end(),
            [this, &params](const Triangle& tri) {
                if (!validate_triangle(tri, last_stats_)) {
                    return true;
                }
                return false;
            });

        size_t removed_count = std::distance(new_end, triangles.end());
        triangles.erase(new_end, triangles.end());
        last_stats_.degenerate_triangles += removed_count;
    }

    last_stats_.valid_triangles = triangles.size();
    mesh.triangles = std::move(triangles);

    // Post-processing
    if (params.validation_level >= ObjLoadParameters::ValidationLevel::STRICT) {
        // Vertex welding (simplified implementation)
        if (params.weld_vertices && mesh.triangles.size() > 1000) {
            // This would require a spatial index for efficient implementation
            // For now, we'll skip this complex optimization
            utils::Logger::instance().debug("Vertex welding not implemented in this version");
        }
    }

    auto validation_end = std::chrono::high_resolution_clock::now();
    last_stats_.validation_time =
        std::chrono::duration<double>(validation_end - validation_start).count();

    finalize_mesh(mesh, source_name, params);
    return {mesh, last_stats_};
}

std::unordered_map<std::string, Material> ObjLoader::load_material_library(const std::string& filename) {
    std::unordered_map<std::string, Material> materials;

    try {
        if (!std::filesystem::exists(filename)) {
            utils::Logger::instance().warn("Material library not found: {}", filename);
            return materials;
        }

        utils::Logger::instance().info("📦 Loading material library: {}", filename);

        std::ifstream file(filename);
        if (!file.is_open()) {
            utils::Logger::instance().warn("Cannot open material library: {}", filename);
            return materials;
        }

        Material current_material;
        std::string line;

        while (std::getline(file, line)) {
            line = trim_string(line);

            if (line.empty() || line[0] == '#') {
                continue;
            }

            if (line.find("newmtl") == 0) {
                // Save previous material if valid
                if (current_material.is_valid()) {
                    materials[current_material.name] = current_material;
                }

                // Start new material
                std::istringstream iss(line);
                std::string command;
                iss >> command >> current_material.name;
            } else if (!current_material.name.empty()) {
                // Parse material properties
                parse_material_line(line, current_material, last_stats_);
            }
        }

        // Save last material
        if (current_material.is_valid()) {
            materials[current_material.name] = current_material;
        }

        utils::Logger::instance().info("✅ Loaded {} materials from {}",
                                      materials.size(), filename);

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error loading material library {}: {}",
                                       filename, e.what());
    }

    return materials;
}

ObjLoadStats ObjLoader::validate_file(const std::string& filename) const {
    ObjLoadStats stats;

    try {
        if (!std::filesystem::exists(filename)) {
            add_error(stats, "File not found: " + filename);
            return stats;
        }

        auto file_size = std::filesystem::file_size(filename);
        stats.input_file_size = file_size;
        stats.file_size_mb = file_size / (1024.0 * 1024.0);

        std::ifstream file(filename);
        if (!file.is_open()) {
            add_error(stats, "Cannot open file for validation");
            return stats;
        }

        std::string line;
        size_t line_number = 0;
        size_t vertex_count = 0;
        size_t face_count = 0;
        size_t material_refs = 0;
        std::unordered_set<std::string> materials;
        std::vector<std::string> mtl_files;

        while (std::getline(file, line)) {
            line_number++;
            line = trim_string(line);

            if (line.empty() || line[0] == '#') continue;

            std::istringstream iss(line);
            std::string command;
            iss >> command;

            if (command == "v") {
                vertex_count++;
            } else if (command == "f") {
                face_count++;
            } else if (command == "mtllib") {
                std::string mtl_file;
                iss >> mtl_file;
                if (!mtl_file.empty()) {
                    mtl_files.push_back(mtl_file);
                }
            } else if (command == "usemtl") {
                std::string material;
                iss >> material;
                if (!material.empty()) {
                    materials.insert(material);
                    material_refs++;
                }
            }
        }

        stats.total_vertices = vertex_count;
        stats.total_faces = face_count;
        stats.material_groups = materials.size();
        stats.materials_loaded = materials.size();

        // Validate face-to-vertex ratio
        if (face_count > 0 && vertex_count < 3) {
            add_warning(stats, "Insufficient vertices for faces");
        }

        // Check for material library existence
        for (const auto& mtl_file : mtl_files) {
            std::filesystem::path source_path(filename);
            std::filesystem::path mtl_path = source_path.parent_path() / mtl_file;
            if (!std::filesystem::exists(mtl_path)) {
                add_warning(stats, "Material library not found: " + mtl_file);
            }
        }

    } catch (const std::exception& e) {
        add_error(stats, "Exception during validation: " + std::string(e.what()));
    }

    return stats;
}

void ObjLoader::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

// Private parsing methods
bool ObjLoader::parse_vertex(const std::string& line, std::vector<Point3D>& vertices, ObjLoadStats& stats) const {
    std::istringstream iss(line);
    std::string command;
    iss >> command;

    if (command != "v") return false;

    double x, y, z, w = 1.0;
    if (!(iss >> x >> y >> z)) {
        return false;
    }

    // Read optional w component (homogeneous coordinate)
    iss >> w;

    // Convert homogeneous coordinates if needed
    if (std::abs(w) > 1e-6) {
        x /= w;
        y /= w;
        z /= w;
    }

    vertices.emplace_back(x, y, z);
    return true;
}

bool ObjLoader::parse_normal(const std::string& line, std::vector<Point3D>& normals, ObjLoadStats& stats) const {
    std::istringstream iss(line);
    std::string command;
    iss >> command;

    if (command != "vn") return false;

    double x, y, z;
    if (!(iss >> x >> y >> z)) {
        return false;
    }

    normals.emplace_back(x, y, z);
    return true;
}

bool ObjLoader::parse_texture_coord(const std::string& line, std::vector<Point2D>& tex_coords, ObjLoadStats& stats) const {
    std::istringstream iss(line);
    std::string command;
    iss >> command;

    if (command != "vt") return false;

    double u, v = 0.0, w = 0.0;
    if (!(iss >> u)) {
        return false;
    }

    iss >> v >> w; // v and w are optional

    tex_coords.emplace_back(u, v); // We only use u,v for 3D printing
    return true;
}

bool ObjLoader::parse_face(const std::string& line, std::vector<Face>& faces,
                          const std::string& current_material,
                          const std::string& current_group,
                          const std::string& current_object, ObjLoadStats& stats) const {
    std::istringstream iss(line);
    std::string command;
    iss >> command;

    if (command != "f") return false;

    Face face;
    face.material_name = current_material;
    face.group_name = current_group;
    face.object_name = current_object;

    // Parse face indices
    std::string vertex_str;
    while (iss >> vertex_str) {
        // Parse vertex/texture/normal indices
        auto components = split_string(vertex_str, '/');

        // Vertex index is required
        if (components.empty()) {
            return false;
        }

        // Parse vertex index (1-based in OBJ, convert to 0-based)
        int vertex_idx = parse_obj_index(components[0], std::numeric_limits<int>::max());
        if (vertex_idx <= 0) return false;
        face.vertex_indices.push_back(vertex_idx - 1);

        // Parse texture coordinate index (optional)
        if (components.size() > 1 && !components[1].empty()) {
            int tex_idx = parse_obj_index(components[1], std::numeric_limits<int>::max());
            if (tex_idx > 0) {
                face.texture_indices.push_back(tex_idx - 1);
            }
        }

        // Parse normal index (optional)
        if (components.size() > 2 && !components[2].empty()) {
            int normal_idx = parse_obj_index(components[2], std::numeric_limits<int>::max());
            if (normal_idx > 0) {
                face.normal_indices.push_back(normal_idx - 1);
            }
        }
    }

    if (face.vertex_indices.size() < 3) {
        return false;
    }

    faces.push_back(face);
    return true;
}

bool ObjLoader::parse_material_line(const std::string& line, Material& material, ObjLoadStats& stats) const {
    std::istringstream iss(line);
    std::string command;
    iss >> command;

    if (command == "Ka") {
        // Ambient color
        double r, g, b;
        if (iss >> r >> g >> b) {
            material.ambient = Point3D(r, g, b);
        }
    } else if (command == "Kd") {
        // Diffuse color
        double r, g, b;
        if (iss >> r >> g >> b) {
            material.diffuse = Point3D(r, g, b);
            material.print_color = Point3D(r, g, b);
        }
    } else if (command == "Ks") {
        // Specular color
        double r, g, b;
        if (iss >> r >> g >> b) {
            material.specular = Point3D(r, g, b);
        }
    } else if (command == "Ke") {
        // Emissive color
        double r, g, b;
        if (iss >> r >> g >> b) {
            material.emissive = Point3D(r, g, b);
        }
    } else if (command == "Ns") {
        // Shininess
        double ns;
        if (iss >> ns) {
            material.shininess = ns;
        }
    } else if (command == "d" || command == "Tr") {
        // Opacity/transparency
        double d;
        if (iss >> d) {
            material.opacity = d;
        }
    } else if (command == "Ni") {
        // Optical density (index of refraction)
        double ni;
        if (iss >> ni) {
            material.optical_density = ni;
        }
    } else if (command == "illum") {
        // Illumination model
        int illum;
        if (iss >> illum) {
            material.illumination_model = illum;
        }
    } else if (command == "map_Ka") {
        // Ambient texture map
        std::string filename;
        std::getline(iss, filename);
        material.ambient_texture_map = trim_string(filename);
    } else if (command == "map_Kd") {
        // Diffuse texture map
        std::string filename;
        std::getline(iss, filename);
        material.diffuse_texture_map = trim_string(filename);
    } else if (command == "map_Ks") {
        // Specular texture map
        std::string filename;
        std::getline(iss, filename);
        material.specular_texture_map = trim_string(filename);
    } else if (command == "map_Bump" || command == "bump") {
        // Normal/bump map
        std::string filename;
        std::getline(iss, filename);
        material.normal_texture_map = trim_string(filename);
    } else if (command == "map_d") {
        // Opacity texture map
        std::string filename;
        std::getline(iss, filename);
        material.opacity_texture_map = trim_string(filename);
    }

    return true;
}

std::vector<Triangle> ObjLoader::triangulate_face(const Face& face, const std::vector<Point3D>& vertices,
                                                  const std::vector<Point3D>& normals,
                                                  const std::vector<Point2D>& tex_coords, ObjLoadStats& stats) const {
    std::vector<Triangle> triangles;

    if (!face.is_valid()) {
        add_warning(last_stats_, "Invalid face with " + std::to_string(face.vertex_indices.size()) + " vertices");
        return triangles;
    }

    // For triangles, just return the triangle
    if (face.is_triangle()) {
        Triangle tri = create_triangle_from_indices(face, 0, 1, 2, vertices, normals, tex_coords);
        triangles.push_back(tri);
        return triangles;
    }

    // For quads, split into two triangles
    if (face.is_quad()) {
        Triangle tri1 = create_triangle_from_indices(face, 0, 1, 2, vertices, normals, tex_coords);
        Triangle tri2 = create_triangle_from_indices(face, 0, 2, 3, vertices, normals, tex_coords);

        triangles.push_back(tri1);
        triangles.push_back(tri2);
        return triangles;
    }

    // For complex polygons (n > 4), use fan triangulation
    // This is a simple approach - more sophisticated triangulation could be used
    for (size_t i = 1; i < face.vertex_indices.size() - 1; ++i) {
        Triangle tri = create_triangle_from_indices(face, 0, i, i + 1, vertices, normals, tex_coords);
        triangles.push_back(tri);
    }

    return triangles;
}

Triangle ObjLoader::create_triangle_from_indices(const Face& face, size_t i1, size_t i2, size_t i3,
                                               const std::vector<Point3D>& vertices,
                                               const std::vector<Point3D>& normals,
                                               const std::vector<Point2D>& tex_coords) const {
    Triangle tri;

    // Get vertices
    if (i1 < face.vertex_indices.size()) {
        size_t vidx = face.vertex_indices[i1];
        if (vidx < vertices.size()) {
            tri.v1 = vertices[vidx];
        }
    }

    if (i2 < face.vertex_indices.size()) {
        size_t vidx = face.vertex_indices[i2];
        if (vidx < vertices.size()) {
            tri.v2 = vertices[vidx];
        }
    }

    if (i3 < face.vertex_indices.size()) {
        size_t vidx = face.vertex_indices[i3];
        if (vidx < vertices.size()) {
            tri.v3 = vertices[vidx];
        }
    }

    // Note: In a full implementation, we would also handle normals and texture coordinates
    // For 3D printing, vertices are the primary concern

    return tri;
}

bool ObjLoader::validate_triangle(const Triangle& tri, ObjLoadStats& stats) const {
    // Check for degenerate triangles
    if (is_degenerate_triangle(tri)) {
        stats.degenerate_triangles++;
        return false;
    }

    // Check for NaN/inf values
    auto is_valid_float = [](double value) {
        return std::isfinite(value) && !std::isnan(value);
    };

    if (!is_valid_float(tri.v1.x) || !is_valid_float(tri.v1.y) || !is_valid_float(tri.v1.z) ||
        !is_valid_float(tri.v2.x) || !is_valid_float(tri.v2.y) || !is_valid_float(tri.v2.z) ||
        !is_valid_float(tri.v3.x) || !is_valid_float(tri.v3.y) || !is_valid_float(tri.v3.z)) {
        stats.errors.push_back("Triangle with invalid floating point values");
        return false;
    }

    return true;
}

bool ObjLoader::is_degenerate_triangle(const Triangle& tri, double threshold) const {
    // Check if triangle has zero area
    double area = calculate_triangle_area(tri);
    if (area < threshold) return true;

    // Check if all vertices are the same
    if (tri.v1 == tri.v2 && tri.v2 == tri.v3) return true;

    // Check if vertices are colinear
    Point3D edge1 = tri.v2 - tri.v1;
    Point3D edge2 = tri.v3 - tri.v1;
    Point3D cross = Point3D(
        edge1.y * edge2.z - edge1.z * edge2.y,
        edge1.z * edge2.x - edge1.x * edge2.z,
        edge1.x * edge2.y - edge1.y * edge2.x
    );

    double cross_length = std::sqrt(cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
    return cross_length < threshold;
}

Point3D ObjLoader::calculate_face_normal(const Face& face, const std::vector<Point3D>& vertices) const {
    if (face.vertex_indices.size() < 3) {
        return Point3D(0, 0, 1); // Default normal
    }

    // Get first three vertices for normal calculation
    Point3D v1 = vertices[face.vertex_indices[0]];
    Point3D v2 = vertices[face.vertex_indices[1]];
    Point3D v3 = vertices[face.vertex_indices[2]];

    Point3D edge1 = v2 - v1;
    Point3D edge2 = v3 - v1;

    Point3D normal(
        edge1.y * edge2.z - edge1.z * edge2.y,
        edge1.z * edge2.x - edge1.x * edge2.z,
        edge1.x * edge2.y - edge1.y * edge2.x
    );

    // Normalize
    double length = std::sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    if (length > 1e-9) {
        normal.x /= length;
        normal.y /= length;
        normal.z /= length;
    }

    return normal;
}

// Utility methods
void ObjLoader::update_progress(double progress, const std::string& stage) {
    if (progress_callback_) {
        progress_callback_(progress);
    }

    // Log significant progress updates
    if (!stage.empty() && (progress == 0.0 || progress == 1.0 ||
        (static_cast<int>(progress * 100) % 10 == 0))) {
        utils::Logger::instance().debug("Progress: {}% - {}",
            static_cast<int>(progress * 100), stage);
    }
}

void ObjLoader::add_error(ObjLoadStats& stats, const std::string& error) const {
    if (stats.errors.size() < 10) { // Limit error count
        stats.errors.push_back(error);
    }
    utils::Logger::instance().error("OBJ Error: {}", error);
}

void ObjLoader::add_warning(ObjLoadStats& stats, const std::string& warning) const {
    if (stats.warnings.size() < 20) { // Limit warning count
        stats.warnings.push_back(warning);
    }
    utils::Logger::instance().warn("OBJ Warning: {}", warning);
}

std::vector<std::string> ObjLoader::split_string(const std::string& str, char delimiter) const {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(str);

    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }

    return tokens;
}

int ObjLoader::parse_obj_index(const std::string& str, int max_value) const {
    try {
        int value = std::stoi(str);
        if (value < 0) {
            // Negative indices are relative to end
            value = max_value + value + 1;
        }
        return value;
    } catch (const std::exception&) {
        return -1;
    }
}

std::string ObjLoader::trim_string(const std::string& str) const {
    auto start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";

    auto end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

void ObjLoader::finalize_mesh(Mesh& mesh, const std::string& source, const ObjLoadParameters& params) {
    // Calculate mesh bounds
    mesh.calculate_bounds();

    // Final statistics
    last_stats_.output_mesh_size = mesh.triangles.size() * sizeof(Triangle);
    last_stats_.peak_memory_usage = last_stats_.output_mesh_size + last_stats_.input_file_size;

    // Calculate loading time
    auto load_end_time = std::chrono::high_resolution_clock::now();
    last_stats_.loading_time =
        std::chrono::duration<double>(load_end_time - load_start_time_).count();

    // Final progress update
    update_progress(1.0, "Loading complete");

    // Log results
    utils::Logger::instance().info(
        "✅ OBJ Loading Complete: {} vertices, {} faces ({} triangles) from {} in {:.3f}s",
        last_stats_.total_vertices, last_stats_.total_faces, last_stats_.valid_triangles,
        source, last_stats_.loading_time
    );

    if (last_stats_.materials_loaded > 0) {
        utils::Logger::instance().info("📦 Loaded {} materials", last_stats_.materials_loaded);
    }

    if (!last_stats_.errors.empty()) {
        utils::Logger::instance().warn("⚠️ Loading completed with {} errors",
                                      last_stats_.errors.size());
    }

    if (!last_stats_.warnings.empty()) {
        utils::Logger::instance().info("ℹ️ Loading completed with {} warnings",
                                      last_stats_.warnings.size());
    }
}

double ObjLoader::calculate_triangle_area(const Triangle& tri) const {
    Point3D edge1 = tri.v2 - tri.v1;
    Point3D edge2 = tri.v3 - tri.v1;
    Point3D cross = Point3D(
        edge1.y * edge2.z - edge1.z * edge2.y,
        edge1.z * edge2.x - edge1.x * edge2.z,
        edge1.x * edge2.y - edge1.y * edge2.x
    );
    return 0.5 * std::sqrt(cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
}

// OBJ Exporter implementation
bool ObjExporter::export_obj(const Mesh& mesh, const std::string& filename,
                           const std::unordered_map<std::string, Material>* materials) {
    return export_obj_with_materials(mesh, filename, "", {});
}

bool ObjExporter::export_obj_with_materials(const Mesh& mesh, const std::string& filename,
                                            const std::string& mtl_filename,
                                            const std::unordered_map<std::string, Material>& materials) {
    try {
        auto stats = validate_for_export(mesh);
        if (!stats.errors.empty()) {
            utils::Logger::instance().error("Mesh validation failed for export: {}",
                                           stats.errors[0]);
            return false;
        }

        std::ofstream file(filename);
        if (!file.is_open()) {
            utils::Logger::instance().error("Cannot create OBJ file: {}", filename);
            return false;
        }

        // Write header
        write_obj_header(file, mtl_filename);

        // Write vertices
        if (!write_obj_vertices(file, mesh)) {
            return false;
        }

        // Write faces
        if (!write_obj_faces(file, mesh)) {
            return false;
        }

        utils::Logger::instance().info("✅ Exported OBJ: {} triangles to {}",
                                      mesh.triangles.size(), filename);
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("OBJ export failed: {}", e.what());
        return false;
    }
}

bool ObjExporter::export_material_library(const std::unordered_map<std::string, Material>& materials,
                                        const std::string& filename) {
    try {
        std::ofstream file(filename);
        if (!file.is_open()) {
            utils::Logger::instance().error("Cannot create MTL file: {}", filename);
            return false;
        }

        file << "# Material library exported by TurboSnail\n";
        file << "# Generated on: " << std::time(nullptr) << "\n\n";

        for (const auto& [name, material] : materials) {
            if (!write_material_properties(file, material)) {
                return false;
            }
        }

        utils::Logger::instance().info("✅ Exported MTL: {} materials to {}",
                                      materials.size(), filename);
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("MTL export failed: {}", e.what());
        return false;
    }
}

ObjLoadStats ObjExporter::validate_for_export(const Mesh& mesh) {
    ObjLoadStats stats;
    stats.total_triangles = mesh.triangles.size();
    stats.valid_triangles = mesh.triangles.size();

    for (const auto& tri : mesh.triangles) {
        // Check for degenerate triangles
        Point3D edge1 = tri.v2 - tri.v1;
        Point3D edge2 = tri.v3 - tri.v1;
        Point3D cross = Point3D(
            edge1.y * edge2.z - edge1.z * edge2.y,
            edge1.z * edge2.x - edge1.x * edge2.z,
            edge1.x * edge2.y - edge1.y * edge2.x
        );

        double area = 0.5 * std::sqrt(cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
        if (area < 1e-9) {
            stats.degenerate_triangles++;
            stats.warnings.push_back("Degenerate triangle found");
        } else {
            stats.valid_triangles++;
        }

        // Check for invalid floating point values
        auto is_valid_float = [](double value) {
            return std::isfinite(value) && !std::isnan(value);
        };

        if (!is_valid_float(tri.v1.x) || !is_valid_float(tri.v1.y) || !is_valid_float(tri.v1.z) ||
            !is_valid_float(tri.v2.x) || !is_valid_float(tri.v2.y) || !is_valid_float(tri.v2.z) ||
            !is_valid_float(tri.v3.x) || !is_valid_float(tri.v3.y) || !is_valid_float(tri.v3.z)) {
            stats.errors.push_back("Triangle with invalid floating point values");
        }
    }

    return stats;
}

bool ObjExporter::write_obj_header(std::ostream& stream, const std::string& mtl_filename) {
    stream << "# OBJ file exported by TurboSnail v1.0.0\n";
    stream << "# Lightning-Fast Precision Slicer\n";
    stream << "# Generated on: " << std::time(nullptr) << "\n\n";

    if (!mtl_filename.empty()) {
        stream << "mtllib " << mtl_filename << "\n\n";
    }

    return true;
}

bool ObjExporter::write_obj_vertices(std::ostream& stream, const Mesh& mesh) {
    // Extract unique vertices (OBJ format requires unique vertex list)
    std::vector<Point3D> unique_vertices;
    std::unordered_map<Point3D, size_t> vertex_map;

    for (const auto& tri : mesh.triangles) {
        for (const auto& vertex : {tri.v1, tri.v2, tri.v3}) {
            if (vertex_map.find(vertex) == vertex_map.end()) {
                vertex_map[vertex] = unique_vertices.size();
                unique_vertices.push_back(vertex);
            }
        }
    }

    // Write vertices
    for (const auto& vertex : unique_vertices) {
        stream << "v " << std::fixed << std::setprecision(6)
               << vertex.x << " " << vertex.y << " " << vertex.z << "\n";
    }

    stream << "\n";

    // Write vertex normals (calculate from triangles)
    for (const auto& vertex : unique_vertices) {
        // Simple normal calculation - in a full implementation,
        // we would average normals from adjacent faces
        stream << "vn 0.0 0.0 1.0\n";
    }

    stream << "\n";
    return true;
}

bool ObjExporter::write_obj_faces(std::ostream& stream, const Mesh& mesh) {
    // Simple face writing - in a full implementation,
    // we would track vertex indices for optimal reuse
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& tri = mesh.triangles[i];
        stream << "f " << (i * 3 + 1) << " " << (i * 3 + 2) << " " << (i * 3 + 3) << "\n";
    }

    return true;
}

bool ObjExporter::write_material_properties(std::ostream& stream, const Material& material) {
    stream << "newmtl " << material.name << "\n";
    stream << "Ka " << material.ambient.x << " " << material.ambient.y << " " << material.ambient.z << "\n";
    stream << "Kd " << material.diffuse.x << " " << material.diffuse.y << " " << material.diffuse.z << "\n";
    stream << "Ks " << material.specular.x << " " << material.specular.y << " " << material.specular.z << "\n";
    stream << "Ns " << material.shininess << "\n";
    stream << "d " << material.opacity << "\n";
    stream << "illum " << material.illumination_model << "\n";
    stream << "\n";

    // Write texture maps if present
    if (!material.diffuse_texture_map.empty()) {
        stream << "map_Kd " << material.diffuse_texture_map << "\n";
    }
    if (!material.normal_texture_map.empty()) {
        stream << "map_Bump " << material.normal_texture_map << "\n";
    }

    stream << "\n";
    return true;
}

// OBJ utility functions implementation
namespace obj_utils {

BoundingBox calculate_bounding_box(const Mesh& mesh) {
    BoundingBox bbox;
    if (mesh.triangles.empty()) {
        bbox.is_valid = false;
        return bbox;
    }

    bbox.min_point = bbox.max_point = mesh.triangles[0].v1;

    for (const auto& tri : mesh.triangles) {
        for (const auto& vertex : {tri.v1, tri.v2, tri.v3}) {
            bbox.min_point.x = std::min(bbox.min_point.x, vertex.x);
            bbox.min_point.y = std::min(bbox.min_point.y, vertex.y);
            bbox.min_point.z = std::min(bbox.min_point.z, vertex.z);
            bbox.max_point.x = std::max(bbox.max_point.x, vertex.x);
            bbox.max_point.y = std::max(bbox.max_point.y, vertex.y);
            bbox.max_point.z = std::max(bbox.max_point.z, vertex.z);
        }
    }

    bbox.is_valid = true;
    return bbox;
}

void center_mesh(Mesh& mesh) {
    auto bbox = calculate_bounding_box(mesh);
    if (!bbox.is_valid) return;

    Point3D center(
        (bbox.min_point.x + bbox.max_point.x) / 2.0,
        (bbox.min_point.y + bbox.max_point.y) / 2.0,
        (bbox.min_point.z + bbox.max_point.z) / 2.0
    );

    for (auto& tri : mesh.triangles) {
        tri.v1.x -= center.x;
        tri.v1.y -= center.y;
        tri.v1.z -= center.z;
        tri.v2.x -= center.x;
        tri.v2.y -= center.y;
        tri.v2.z -= center.z;
        tri.v3.x -= center.x;
        tri.v3.y -= center.y;
        tri.v3.z -= center.z;
    }
}

void scale_to_unit(Mesh& mesh) {
    auto bbox = calculate_bounding_box(mesh);
    if (!bbox.is_valid) return;

    Point3D size = bbox.max_point - bbox.min_point;
    double max_dimension = std::max(std::max(size.x, size.y), size.z);

    if (max_dimension < 1e-9) return;

    double scale = 1.0 / max_dimension;

    for (auto& tri : mesh.triangles) {
        tri.v1.x *= scale;
        tri.v1.y *= scale;
        tri.v1.z *= scale;
        tri.v2.x *= scale;
        tri.v2.y *= scale;
        tri.v2.z *= scale;
        tri.v3.x *= scale;
        tri.v3.y *= scale;
        tri.v3.z *= scale;
    }
}

ObjLoadStats calculate_mesh_stats(const Mesh& mesh) {
    ObjLoadStats stats;
    stats.total_triangles = mesh.triangles.size();
    stats.valid_triangles = mesh.triangles.size();

    Point3D min_point, max_point;

    for (const auto& tri : mesh.triangles) {
        // Check for degenerate triangles
        Point3D edge1 = tri.v2 - tri.v1;
        Point3D edge2 = tri.v3 - tri.v1;
        Point3D cross = Point3D(
            edge1.y * edge2.z - edge1.z * edge2.y,
            edge1.z * edge2.x - edge1.x * edge2.z,
            edge1.x * edge2.y - edge1.y * edge2.x
        );

        double area = 0.5 * std::sqrt(cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
        if (area < 1e-9) {
            stats.degenerate_triangles++;
            stats.valid_triangles--;
        }

        // Update bounds
        if (stats.total_triangles == 1) {
            min_point = max_point = tri.v1;
        }
        min_point.x = std::min(min_point.x, std::min(tri.v1.x, std::min(tri.v2.x, tri.v3.x)));
        min_point.y = std::min(min_point.y, std::min(tri.v1.y, std::min(tri.v2.y, tri.v3.y)));
        min_point.z = std::min(min_point.z, std::min(tri.v1.z, std::min(tri.v2.z, tri.v3.z)));
        max_point.x = std::max(max_point.x, std::max(tri.v1.x, std::max(tri.v2.x, tri.v3.x)));
        max_point.y = std::max(max_point.y, std::max(tri.v1.y, std::max(tri.v2.y, tri.v3.y)));
        max_point.z = std::max(max_point.z, std::max(tri.v1.z, std::max(tri.v2.z, tri.v3.z)));
    }

    stats.min_bounds = min_point;
    stats.max_bounds = max_point;
    stats.output_mesh_size = mesh.triangles.size() * sizeof(Triangle);

    return stats;
}

size_t estimate_export_size(const Mesh& mesh) {
    // Estimate based on average vertex count and triangle count
    // OBJ format typically uses ~30-50 bytes per triangle
    return mesh.triangles.size() * 40;
}

bool is_obj_file(const std::string& filename) {
    std::string ext = std::filesystem::path(filename).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext == ".obj";
}

std::vector<std::string> find_material_libraries(const std::string& obj_filename) {
    std::vector<std::string> mtl_files;

    try {
        std::ifstream file(obj_filename);
        if (!file.is_open()) {
            return mtl_files;
        }

        std::string line;
        while (std::getline(file, line)) {
            line = trim_string(line);
            if (line.empty() || line[0] == '#') continue;

            std::istringstream iss(line);
            std::string command;
            iss >> command;

            if (command == "mtllib") {
                std::string mtl_file;
                iss >> mtl_file;
                if (!mtl_file.empty()) {
                    mtl_files.push_back(mtl_file);
                }
            }
        }

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error finding material libraries: {}", e.what());
    }

    return mtl_files;
}

} // namespace obj_utils

} // namespace io
} // namespace turbo_snail