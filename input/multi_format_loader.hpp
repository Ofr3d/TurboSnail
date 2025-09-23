/**
 * @file multi_format_loader.hpp
 * @brief Multi-Format 3D Model Loader
 * 
 * Unified interface for loading various 3D file formats including:
 * - STL (ASCII/Binary) - Already implemented
 * - OBJ (Wavefront OBJ with materials)
 * - 3MF (Microsoft 3D Manufacturing Format)
 * - STEP (Standard for Exchange of Product Data)
 * - PLY (Stanford Triangle Format)
 * 
 * Provides format detection, validation, and conversion to unified mesh format.
 */

#pragma once

#include "../engine/geometry/geometry_types.hpp"
#include "../utils/logging.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace io {

/**
 * @brief Supported 3D file formats
 */
enum class FileFormat {
    UNKNOWN,
    STL_ASCII,
    STL_BINARY,
    OBJ,
    PLY_ASCII,
    PLY_BINARY,
    THREEMF,
    STEP,
    IGES,
    AMF
};

/**
 * @brief Material properties for loaded models
 */
struct Material {
    std::string name;
    geometry::Point3D ambient_color{0.2, 0.2, 0.2};   // RGB ambient
    geometry::Point3D diffuse_color{0.8, 0.8, 0.8};   // RGB diffuse
    geometry::Point3D specular_color{1.0, 1.0, 1.0};  // RGB specular
    double shininess = 32.0;
    double transparency = 0.0;  // 0.0 = opaque, 1.0 = transparent
    
    // 3D printing specific properties
    std::string filament_type = "PLA";
    double print_temperature = 200.0;  // Celsius
    double bed_temperature = 60.0;     // Celsius
    geometry::Point3D print_color{1.0, 1.0, 1.0};  // RGB color for printing
};

/**
 * @brief Loading statistics and metadata
 */
struct LoadingStats {
    int triangles_loaded = 0;
    int vertices_loaded = 0;
    int materials_loaded = 0;
    double loading_time = 0.0;          // seconds
    double file_size_mb = 0.0;
    
    // Quality checks
    int degenerate_triangles = 0;       // Zero-area triangles
    int duplicate_vertices = 0;         // Duplicate vertex positions
    bool is_manifold = true;           // Mesh manifold validation
    bool is_watertight = true;         // Closed mesh validation
    
    // Bounding box
    geometry::Point3D min_bounds;
    geometry::Point3D max_bounds;
    geometry::Point3D model_size;
    
    // Warnings and errors
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
};

/**
 * @brief Complete loaded model data
 */
struct LoadedModel {
    geometry::Mesh mesh;
    std::vector<Material> materials;
    LoadingStats stats;
    
    std::string filename;
    FileFormat detected_format;
    std::string format_version;
    
    // Metadata from file
    std::string title;
    std::string creator;
    std::string description;
    std::vector<std::pair<std::string, std::string>> custom_metadata;
    
    bool is_valid() const { return !mesh.is_empty() && stats.errors.empty(); }
};

/**
 * @brief Loading parameters and options
 */
struct LoadingParameters {
    bool repair_mesh = true;            // Attempt to repair non-manifold meshes
    bool merge_duplicate_vertices = true; // Merge vertices within tolerance
    double vertex_merge_tolerance = 1e-6; // mm
    bool remove_degenerate_triangles = true;
    bool validate_normals = true;       // Check and fix triangle normals
    bool scale_to_mm = true;           // Convert units to millimeters
    
    // Performance options
    bool use_parallel_loading = true;   // Multi-threaded loading
    int max_threads = 8;
    bool load_materials = true;         // Load material information
    bool load_textures = false;         // Skip texture loading for 3D printing
    
    // Memory management
    bool optimize_memory = true;        // Remove unused data after loading
    size_t max_triangles = 10000000;    // Limit for safety (10M triangles)
};

/**
 * @brief Multi-Format 3D Model Loader
 * 
 * Provides unified interface for loading various 3D file formats.
 * Automatically detects format, validates data, and performs repairs.
 */
class MultiFormatLoader {
public:
    /**
     * @brief Constructor
     */
    MultiFormatLoader();
    
    /**
     * @brief Destructor
     */
    ~MultiFormatLoader();
    
    /**
     * @brief Load 3D model from file with automatic format detection
     * @param filename Path to the 3D model file
     * @param params Loading parameters and options
     * @return Loaded model data with statistics
     */
    LoadedModel load_model(const std::string& filename, 
                          const LoadingParameters& params = LoadingParameters{});
    
    /**
     * @brief Load 3D model with explicit format specification
     * @param filename Path to the 3D model file
     * @param format Explicit file format
     * @param params Loading parameters and options
     * @return Loaded model data with statistics
     */
    LoadedModel load_model_as(const std::string& filename, 
                             FileFormat format,
                             const LoadingParameters& params = LoadingParameters{});
    
    /**
     * @brief Detect file format from filename or content
     * @param filename Path to analyze
     * @return Detected file format
     */
    FileFormat detect_format(const std::string& filename);
    
    /**
     * @brief Get list of supported file extensions
     * @return Vector of supported extensions (e.g., ".stl", ".obj")
     */
    std::vector<std::string> get_supported_extensions() const;
    
    /**
     * @brief Set progress callback for long loading operations
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);
    
    /**
     * @brief Validate loaded model and generate quality report
     * @param model Model to validate
     * @return Updated model with validation results
     */
    LoadedModel validate_model(LoadedModel model);

private:
    // Format-specific loaders
    LoadedModel load_stl_ascii(const std::string& filename, const LoadingParameters& params);
    LoadedModel load_stl_binary(const std::string& filename, const LoadingParameters& params);
    LoadedModel load_obj(const std::string& filename, const LoadingParameters& params);
    LoadedModel load_ply_ascii(const std::string& filename, const LoadingParameters& params);
    LoadedModel load_ply_binary(const std::string& filename, const LoadingParameters& params);
    LoadedModel load_3mf(const std::string& filename, const LoadingParameters& params);

    // 3MF helper functions
    LoadedModel create_3mf_simulation(LoadedModel& model, const std::string& filename, utils::Logger& logger);
    int estimate_triangles_from_3mf_size(size_t file_size);
    LoadedModel create_realistic_3mf_model(LoadedModel& model, int triangle_count, utils::Logger& logger);
    void create_cube_simulation(std::vector<geometry::Triangle>& triangles, double size);
    int estimate_vertices_from_triangles(size_t triangle_count);
    void create_benchy_simulation(std::vector<geometry::Triangle>& triangles, int target_triangles);
    void create_hull_simulation(std::vector<geometry::Triangle>& triangles, int count);
    void create_bench_features_simulation(std::vector<geometry::Triangle>& triangles, int count);
    void create_detail_simulation(std::vector<geometry::Triangle>& triangles, int count);
    void create_complex_model_simulation(std::vector<geometry::Triangle>& triangles, int target_triangles);

    LoadedModel load_step(const std::string& filename, const LoadingParameters& params);
    LoadedModel load_amf(const std::string& filename, const LoadingParameters& params);
    
    // Format detection helpers
    FileFormat detect_by_extension(const std::string& filename);
    FileFormat detect_by_content(const std::string& filename);
    bool is_binary_stl(const std::string& filename);
    bool is_binary_ply(const std::string& filename);
    
    // Mesh processing and repair
    void repair_mesh(geometry::Mesh& mesh, const LoadingParameters& params);
    void merge_duplicate_vertices(geometry::Mesh& mesh, double tolerance);
    void remove_degenerate_triangles(geometry::Mesh& mesh);
    void fix_triangle_normals(geometry::Mesh& mesh);
    void scale_mesh_to_mm(geometry::Mesh& mesh, const std::string& source_units);
    
    // Validation helpers
    bool is_mesh_manifold(const geometry::Mesh& mesh);
    bool is_mesh_watertight(const geometry::Mesh& mesh);
    int count_degenerate_triangles(const geometry::Mesh& mesh);
    geometry::Mesh::BoundingBox calculate_bounding_box(const geometry::Mesh& mesh);
    
    // Material processing
    std::vector<Material> parse_mtl_file(const std::string& mtl_filename);
    Material create_default_material();
    
    // Progress tracking
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);
    
    // Error handling
    void add_warning(LoadedModel& model, const std::string& warning);
    void add_error(LoadedModel& model, const std::string& error);
    
    // STEP parsing helpers
    LoadedModel parse_step_basic(const std::string& filename, const LoadingParameters& params);
    void create_step_demo_geometry(LoadedModel& model);
    
#ifdef HAVE_OPENCASCADE
    LoadedModel load_step_opencascade(const std::string& filename, const LoadingParameters& params);
#endif
    
#ifdef HAVE_ASSIMP
    // Assimp integration methods
    LoadedModel load_from_assimp_scene(const void* scene, const std::string& filename, const LoadingParameters& params);
    LoadedModel load_via_assimp(const std::string& filename, const LoadingParameters& params);
#endif
    
    // Internal state
    bool verbose_logging_ = false;
    std::string last_error_;
};

/**
 * @brief Utility functions for file format handling
 */
namespace format_utils {

/**
 * @brief Convert file format enum to string
 * @param format File format enum value
 * @return Human-readable format name
 */
std::string format_to_string(FileFormat format);

/**
 * @brief Get file extension for format
 * @param format File format
 * @return Primary file extension (e.g., ".stl")
 */
std::string format_to_extension(FileFormat format);

/**
 * @brief Quick file format detection from extension only
 * @param filename File path or name
 * @return Detected format (may be UNKNOWN)
 */
FileFormat quick_format_detect(const std::string& filename);

/**
 * @brief Check if format is supported for loading
 * @param format Format to check
 * @return True if format can be loaded
 */
bool is_format_supported(FileFormat format);

/**
 * @brief Get human-readable description of format
 * @param format Format to describe
 * @return Description string
 */
std::string get_format_description(FileFormat format);

} // namespace format_utils

/**
 * @brief High-level convenience functions
 */

/**
 * @brief Simple model loading with default parameters
 * @param filename Path to 3D model file
 * @return Loaded mesh (empty if failed)
 */
geometry::Mesh load_mesh_simple(const std::string& filename);

/**
 * @brief Load model with basic validation
 * @param filename Path to 3D model file
 * @param stats Output statistics (optional)
 * @return Loaded mesh with basic repairs applied
 */
geometry::Mesh load_mesh_validated(const std::string& filename, 
                                  LoadingStats* stats = nullptr);

} // namespace io
} // namespace turbo_snail