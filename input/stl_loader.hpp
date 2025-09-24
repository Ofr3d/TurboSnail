/**
 * @file stl_loader.hpp
 * @brief Industrial-strength STL file loader with comprehensive validation
 *
 * Features:
 * - Binary and ASCII STL format support
 * - Memory-mapped file I/O for large files
 * - Endian-aware binary parsing
 * - Robust error handling and validation
 * - Progress reporting for large files
 * - Malformed file recovery
 * - Triangle validation and repair
 * - Memory-efficient processing (<2x file size)
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <cstdint>
#include <chrono>

#include "../input/types.hpp"
#include "../input/mesh.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace io {

/**
 * @brief STL loading statistics and diagnostics
 */
struct StlLoadStats {
    size_t total_triangles = 0;
    size_t valid_triangles = 0;
    size_t degenerate_triangles = 0;
    size_t flipped_normals = 0;
    size_t fixed_normals = 0;
    size_t removed_triangles = 0;

    double file_size_mb = 0.0;
    double loading_time = 0.0;
    double validation_time = 0.0;

    std::vector<std::string> warnings;
    std::vector<std::string> errors;

    // Memory usage tracking
    size_t peak_memory_usage = 0;
    size_t input_file_size = 0;
    size_t output_mesh_size = 0;

    bool is_valid() const { return errors.empty() && valid_triangles > 0; }
};

/**
 * @brief STL loading parameters for fine-tuning behavior
 */
struct StlLoadParameters {
    // File handling
    bool use_memory_mapping = true;
    size_t memory_threshold_mb = 100; // Use memory mapping for files > 100MB

    // Validation levels
    enum class ValidationLevel {
        BASIC,      // Basic format validation
        STRICT,     // Strict validation with repair
        PARANOID    // Maximum validation with detailed diagnostics
    };
    ValidationLevel validation_level = ValidationLevel::STRICT;

    // Triangle processing
    bool remove_degenerate_triangles = true;
    bool fix_triangle_normals = true;
    bool merge_duplicate_vertices = true;
    double vertex_merge_threshold = 1e-6;

    // Performance vs quality trade-offs
    bool enable_progress_reporting = true;
    size_t progress_update_interval = 10000; // Update progress every N triangles

    // Error handling
    bool continue_on_errors = true;
    size_t max_errors_to_report = 10;

    // Memory management
    bool enable_memory_pool = true;
    size_t initial_triangle_capacity = 10000;
};

/**
 * @brief Industrial-strength STL file loader
 *
 * This class provides comprehensive STL file loading with:
 * - Robust binary and ASCII format detection
 * - Memory-mapped I/O for large files
 * - Endian-aware parsing
 * - Comprehensive validation and repair
 * - Progress reporting
 * - Error recovery
 */
class StlLoader {
public:
    StlLoader();
    ~StlLoader();

    /**
     * @brief Load STL file with specified parameters
     * @param filename Path to STL file
     * @param params Loading parameters
     * @return Loaded mesh and statistics
     */
    std::pair<Mesh, StlLoadStats> load_file(const std::string& filename,
                                           const StlLoadParameters& params = {});

    /**
     * @brief Load STL file from memory buffer
     * @param data Memory buffer containing STL data
     * @param size Size of buffer in bytes
     * @param params Loading parameters
     * @return Loaded mesh and statistics
     */
    std::pair<Mesh, StlLoadStats> load_from_memory(const uint8_t* data, size_t size,
                                                   const StlLoadParameters& params = {});

    /**
     * @brief Detect if STL file is binary or ASCII format
     * @param filename Path to STL file
     * @return true if binary, false if ASCII or invalid
     */
    bool is_binary_stl(const std::string& filename) const;

    /**
     * @brief Validate STL file format without loading
     * @param filename Path to STL file
     * @return Validation result with detailed information
     */
    StlLoadStats validate_file(const std::string& filename) const;

    /**
     * @brief Set progress callback for long operations
     * @param callback Function to call with progress updates (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

    /**
     * @brief Get detailed diagnostics for last load operation
     * @return Reference to load statistics
     */
    const StlLoadStats& get_last_stats() const { return last_stats_; }

    /**
     * @brief Get supported file extensions
     * @return Vector of supported file extensions
     */
    static std::vector<std::string> get_supported_extensions() {
        return {".stl", ".STL"};
    }

private:
    // Core loading methods
    std::pair<Mesh, StlLoadStats> load_binary_stl(const std::string& filename,
                                                 const StlLoadParameters& params);
    std::pair<Mesh, StlLoadStats> load_ascii_stl(const std::string& filename,
                                                 const StlLoadParameters& params);

    // Memory-mapped file loading
    std::pair<Mesh, StlLoadStats> load_binary_stl_mapped(const std::string& filename,
                                                         const StlLoadParameters& params);

    // Validation and repair methods
    bool validate_triangle(const Triangle& tri, StlLoadStats& stats) const;
    bool fix_triangle_normal(Triangle& tri, StlLoadStats& stats) const;
    bool is_degenerate_triangle(const Triangle& tri, double threshold = 1e-9) const;

    // Memory management
    struct MappedFile;
    std::unique_ptr<MappedFile> open_memory_mapped_file(const std::string& filename);
    void close_memory_mapped_file(std::unique_ptr<MappedFile>& mapped_file);

    // Utility methods
    uint32_t read_uint32_le(const uint8_t* data) const;
    float read_float_le(const uint8_t* data) const;
    void update_progress(double progress, const std::string& stage = "");

    // Error handling
    void add_error(StlLoadStats& stats, const std::string& error) const;
    void add_warning(StlLoadStats& stats, const std::string& warning) const;

    // Member variables
    StlLoadStats last_stats_;
    std::function<void(double)> progress_callback_;
    std::chrono::high_resolution_clock::time_point load_start_time_;

    // Constants
    static constexpr size_t STL_BINARY_HEADER_SIZE = 80;
    static constexpr size_t STL_TRIANGLE_SIZE = 50; // 12 (normal) + 36 (vertices) + 2 (attribute)
    static constexpr size_t BINARY_STL_MIN_SIZE = 84; // Header + triangle count
    static constexpr double DEFAULT_VERTEX_MERGE_THRESHOLD = 1e-6;
    static constexpr size_t MEMORY_MAPPING_THRESHOLD_MB = 100;
};

/**
 * @brief STL export functionality
 */
class StlExporter {
public:
    /**
     * @brief Export mesh to STL file
     * @param mesh Mesh to export
     * @param filename Output filename
     * @param binary_format Use binary format (true) or ASCII (false)
     * @return true if successful, false on error
     */
    static bool export_stl(const Mesh& mesh, const std::string& filename, bool binary_format = true);

    /**
     * @brief Export mesh to STL with custom header
     * @param mesh Mesh to export
     * @param filename Output filename
     * @param header Custom header text (max 80 chars for binary)
     * @param binary_format Use binary format (true) or ASCII (false)
     * @return true if successful, false on error
     */
    static bool export_stl_with_header(const Mesh& mesh, const std::string& filename,
                                      const std::string& header, bool binary_format = true);

    /**
     * @brief Validate mesh before export
     * @param mesh Mesh to validate
     * @return Validation result with error/warning messages
     */
    static StlLoadStats validate_for_export(const Mesh& mesh);

private:
    static bool export_binary_stl(const Mesh& mesh, const std::string& filename,
                                 const std::string& header = "");
    static bool export_ascii_stl(const Mesh& mesh, const std::string& filename,
                                const std::string& header = "");

    static std::string generate_default_header();
};

/**
 * @brief Utility functions for STL file operations
 */
namespace stl_utils {
    /**
     * @brief Calculate triangle normal using cross product
     * @param tri Triangle to calculate normal for
     * @return Normalized normal vector
     */
    Point3D calculate_triangle_normal(const Triangle& tri);

    /**
     * @brief Check if triangle normal is flipped (pointing inward)
     * @param tri Triangle to check
     * @return true if normal is flipped, false otherwise
     */
    bool is_normal_flipped(const Triangle& tri);

    /**
     * @brief Fix triangle normal orientation
     * @param tri Triangle to fix
     * @return true if normal was flipped, false otherwise
     */
    bool fix_normal_orientation(Triangle& tri);

    /**
     * @brief Calculate mesh statistics
     * @param mesh Mesh to analyze
     * @return Statistics about the mesh
     */
    StlLoadStats calculate_mesh_stats(const Mesh& mesh);

    /**
     * @brief Estimate file size for exported STL
     * @param mesh Mesh to export
     * @param binary_format Use binary format
     * @return Estimated file size in bytes
     */
    size_t estimate_export_size(const Mesh& mesh, bool binary_format = true);

    /**
     * @brief Check if file appears to be STL format
     * @param filename Path to check
     * @return true if file appears to be STL format
     */
    bool is_stl_file(const std::string& filename);
}

} // namespace io
} // namespace turbo_snail