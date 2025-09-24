/**
 * @file obj_loader.hpp
 * @brief Enhanced OBJ file loader with industrial-strength parsing
 *
 * Features:
 * - Complete OBJ format support (vertices, faces, normals, texture coordinates)
 * - Material file (.mtl) parsing
 * - Robust error handling and validation
 * - Memory-efficient processing
 * - Progress reporting for large files
 * - Support for complex polygon triangulation
 * - Texture coordinate and normal handling
 * - Group and object support
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <unordered_map>

#include "../input/types.hpp"
#include "../input/mesh.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace io {

/**
 * @brief OBJ loading statistics and diagnostics
 */
struct ObjLoadStats {
    size_t total_vertices = 0;
    size_t total_faces = 0;
    size_t total_triangles = 0;
    size_t valid_triangles = 0;
    size_t degenerate_triangles = 0;
    size_t material_groups = 0;
    size_t object_groups = 0;

    double file_size_mb = 0.0;
    double loading_time = 0.0;
    double validation_time = 0.0;

    std::vector<std::string> warnings;
    std::vector<std::string> errors;

    // Material statistics
    size_t materials_loaded = 0;
    size_t texture_coordinates_loaded = 0;
    size_t normals_loaded = 0;

    // Memory usage tracking
    size_t peak_memory_usage = 0;
    size_t input_file_size = 0;
    size_t output_mesh_size = 0;

    bool is_valid() const { return errors.empty() && valid_triangles > 0; }
};

/**
 * @brief Material properties from MTL files
 */
struct Material {
    std::string name;

    // Basic material properties
    Point3D ambient = Point3D(0.2, 0.2, 0.2);
    Point3D diffuse = Point3D(0.8, 0.8, 0.8);
    Point3D specular = Point3D(1.0, 1.0, 1.0);
    Point3D emissive = Point3D(0.0, 0.0, 0.0);

    // Material parameters
    double shininess = 32.0;
    double opacity = 1.0;
    double optical_density = 1.0; // Index of refraction

    // Texture maps
    std::string ambient_texture_map;
    std::string diffuse_texture_map;
    std::string specular_texture_map;
    std::string normal_texture_map;
    std::string opacity_texture_map;

    // Illumination model
    int illumination_model = 2; // 2 = highlight on

    // 3D printing specific properties
    std::string filament_type = "PLA";
    double print_temperature = 210.0;
    double bed_temperature = 60.0;
    Point3D print_color = Point3D(1.0, 1.0, 1.0);

    bool is_valid() const { return !name.empty(); }
};

/**
 * @brief OBJ loading parameters for fine-tuning behavior
 */
struct ObjLoadParameters {
    // File handling
    bool load_materials = true;
    bool load_textures = false; // Texture loading not implemented for 3D printing
    bool load_normals = true;
    bool load_texture_coordinates = true;

    // Geometry processing
    bool auto_triangulate = true;
    bool remove_degenerate_triangles = true;
    bool weld_vertices = false;
    double vertex_weld_threshold = 1e-6;

    // Validation levels
    enum class ValidationLevel {
        BASIC,      // Basic format validation
        STRICT,     // Strict validation with repair
        PARANOID    // Maximum validation with detailed diagnostics
    };
    ValidationLevel validation_level = ValidationLevel::STRICT;

    // Performance vs quality trade-offs
    bool enable_progress_reporting = true;
    size_t progress_update_interval = 10000; // Update progress every N faces

    // Error handling
    bool continue_on_errors = true;
    size_t max_errors_to_report = 10;

    // Memory management
    bool enable_memory_pool = true;
    size_t initial_vertex_capacity = 10000;
    size_t initial_face_capacity = 10000;

    // Group handling
    bool load_groups = true;
    bool load_objects = true;
    bool merge_all_groups = false; // If true, ignore groups/objects
};

/**
 * @brief Face data structure for complex polygons
 */
struct Face {
    std::vector<int> vertex_indices;     // 1-based indices as in OBJ format
    std::vector<int> texture_indices;    // Optional texture coordinates
    std::vector<int> normal_indices;      // Optional normals

    std::string material_name;
    std::string group_name;
    std::string object_name;

    bool has_texture_coords() const { return !texture_indices.empty(); }
    bool has_normals() const { return !normal_indices.empty(); }
    bool is_quad() const { return vertex_indices.size() == 4; }
    bool is_triangle() const { return vertex_indices.size() == 3; }
    bool is_valid() const { return vertex_indices.size() >= 3; }
};

/**
 * @brief Industrial-strength OBJ file loader
 *
 * This class provides comprehensive OBJ file loading with:
 * - Complete OBJ format support
 * - Material file (.mtl) parsing
 * - Robust error handling and validation
 * - Progress reporting
 * - Memory-efficient processing
 */
class ObjLoader {
public:
    ObjLoader();
    ~ObjLoader();

    /**
     * @brief Load OBJ file with specified parameters
     * @param filename Path to OBJ file
     * @param params Loading parameters
     * @return Loaded mesh and statistics
     */
    std::pair<Mesh, ObjLoadStats> load_file(const std::string& filename,
                                           const ObjLoadParameters& params = {});

    /**
     * @brief Load OBJ file from memory buffer
     * @param data Memory buffer containing OBJ data
     * @param size Size of buffer in bytes
     * @param params Loading parameters
     * @return Loaded mesh and statistics
     */
    std::pair<Mesh, ObjLoadStats> load_from_memory(const uint8_t* data, size_t size,
                                                   const ObjLoadParameters& params = {});

    /**
     * @brief Load material library file
     * @param filename Path to MTL file
     * @return Map of material names to material properties
     */
    std::unordered_map<std::string, Material> load_material_library(const std::string& filename);

    /**
     * @brief Validate OBJ file format without loading
     * @param filename Path to OBJ file
     * @return Validation result with detailed information
     */
    ObjLoadStats validate_file(const std::string& filename) const;

    /**
     * @brief Set progress callback for long operations
     * @param callback Function to call with progress updates (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

    /**
     * @brief Get detailed diagnostics for last load operation
     * @return Reference to load statistics
     */
    const ObjLoadStats& get_last_stats() const { return last_stats_; }

    /**
     * @brief Get loaded materials from last operation
     * @return Reference to materials map
     */
    const std::unordered_map<std::string, Material>& get_materials() const { return materials_; }

    /**
     * @brief Get supported file extensions
     * @return Vector of supported file extensions
     */
    static std::vector<std::string> get_supported_extensions() {
        return {".obj", ".OBJ"};
    }

private:
    // Core loading methods
    std::pair<Mesh, ObjLoadStats> load_obj_from_stream(std::istream& stream,
                                                       const std::string& source_name,
                                                       const ObjLoadParameters& params);

    // Parsing methods
    bool parse_vertex(const std::string& line, std::vector<Point3D>& vertices, ObjLoadStats& stats) const;
    bool parse_normal(const std::string& line, std::vector<Point3D>& normals, ObjLoadStats& stats) const;
    bool parse_texture_coord(const std::string& line, std::vector<Point2D>& tex_coords, ObjLoadStats& stats) const;
    bool parse_face(const std::string& line, std::vector<Face>& faces, const std::string& current_material,
                   const std::string& current_group, const std::string& current_object, ObjLoadStats& stats) const;

    // Material parsing
    bool parse_material_library(const std::string& filename, std::unordered_map<std::string, Material>& materials);
    bool parse_material_line(const std::string& line, Material& current_material, ObjLoadStats& stats) const;

    // Geometry processing
    std::vector<Triangle> triangulate_face(const Face& face, const std::vector<Point3D>& vertices,
                                         const std::vector<Point3D>& normals,
                                         const std::vector<Point2D>& tex_coords,
                                         ObjLoadStats& stats) const;
    Triangle create_triangle_from_indices(const Face& face, size_t i1, size_t i2, size_t i3,
                                        const std::vector<Point3D>& vertices,
                                        const std::vector<Point3D>& normals,
                                        const std::vector<Point2D>& tex_coords) const;

    // Validation and repair methods
    bool validate_triangle(const Triangle& tri, ObjLoadStats& stats) const;
    bool is_degenerate_triangle(const Triangle& tri, double threshold = 1e-9) const;
    Point3D calculate_face_normal(const Face& face, const std::vector<Point3D>& vertices) const;

    // Utility methods
    void update_progress(double progress, const std::string& stage = "");
    void add_error(ObjLoadStats& stats, const std::string& error) const;
    void add_warning(ObjLoadStats& stats, const std::string& warning) const;
    std::vector<std::string> split_string(const std::string& str, char delimiter) const;
    int parse_obj_index(const std::string& str, int max_value) const;
    std::string trim_string(const std::string& str) const;

    // Member variables
    ObjLoadStats last_stats_;
    std::unordered_map<std::string, Material> materials_;
    std::function<void(double)> progress_callback_;
    std::chrono::high_resolution_clock::time_point load_start_time_;

    // Constants
    static constexpr double DEFAULT_VERTEX_WELD_THRESHOLD = 1e-6;
    static constexpr size_t PROGRESS_UPDATE_INTERVAL = 10000;
};

/**
 * @brief OBJ export functionality
 */
class ObjExporter {
public:
    /**
     * @brief Export mesh to OBJ file
     * @param mesh Mesh to export
     * @param filename Output filename
     * @param materials Optional materials map
     * @return true if successful, false on error
     */
    static bool export_obj(const Mesh& mesh, const std::string& filename,
                          const std::unordered_map<std::string, Material>* materials = nullptr);

    /**
     * @brief Export mesh to OBJ with material library
     * @param mesh Mesh to export
     * @param filename Output filename
     * @param mtl_filename Material library filename
     * @param materials Materials to export
     * @return true if successful, false on error
     */
    static bool export_obj_with_materials(const Mesh& mesh, const std::string& filename,
                                          const std::string& mtl_filename,
                                          const std::unordered_map<std::string, Material>& materials);

    /**
     * @brief Export material library
     * @param materials Materials to export
     * @param filename Output filename
     * @return true if successful, false on error
     */
    static bool export_material_library(const std::unordered_map<std::string, Material>& materials,
                                       const std::string& filename);

    /**
     * @brief Validate mesh before export
     * @param mesh Mesh to validate
     * @return Validation result with error/warning messages
     */
    static ObjLoadStats validate_for_export(const Mesh& mesh);

private:
    static bool write_obj_header(std::ostream& stream, const std::string& mtl_filename = "");
    static bool write_obj_vertices(std::ostream& stream, const Mesh& mesh);
    static bool write_obj_faces(std::ostream& stream, const Mesh& mesh);
    static bool write_material_properties(std::ostream& stream, const Material& material);
};

/**
 * @brief Utility functions for OBJ file operations
 */
namespace obj_utils {
    /**
     * @brief Calculate mesh bounding box
     * @param mesh Mesh to analyze
     * @return Bounding box with min and max points
     */
    BoundingBox calculate_bounding_box(const Mesh& mesh);

    /**
     * @center mesh at origin
     * @param mesh Mesh to center
     */
    void center_mesh(Mesh& mesh);

    /**
     * @brief Scale mesh to unit size
     * @param mesh Mesh to scale
     */
    void scale_to_unit(Mesh& mesh);

    /**
     * @brief Calculate mesh statistics
     * @param mesh Mesh to analyze
     * @return Statistics about the mesh
     */
    ObjLoadStats calculate_mesh_stats(const Mesh& mesh);

    /**
     * @brief Estimate file size for exported OBJ
     * @param mesh Mesh to export
     * @return Estimated file size in bytes
     */
    size_t estimate_export_size(const Mesh& mesh);

    /**
     * @brief Check if file appears to be OBJ format
     * @param filename Path to check
     * @return true if file appears to be OBJ format
     */
    bool is_obj_file(const std::string& filename);

    /**
     * @brief Find material library files referenced in OBJ
     * @param obj_filename OBJ file to analyze
     * @return Vector of material library filenames
     */
    std::vector<std::string> find_material_libraries(const std::string& obj_filename);
}

} // namespace io
} // namespace turbo_snail