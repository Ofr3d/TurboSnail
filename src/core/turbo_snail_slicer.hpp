#pragma once

/**
 * @file turbo_snail_slicer.hpp
 * @brief Main Turbo Snail Slicer class - Intelligent production-grade slicer
 * 
 * This is the primary interface for the Turbo Snail engine. It provides a clear,
 * easy-to-use API that abstracts all the complex internal operations.
 * 
 * Design Philosophy: "Slow and steady precision with explosive performance"
 * - Simple, intuitive API
 * - Clear error reporting  
 * - Modular components that can be easily replaced/upgraded
 * - Comprehensive logging for debugging
 * - Graceful fallbacks when optional libraries are missing
 * - AI-powered optimization for production quality
 */

#include "geometry/geometry_types.hpp"
#include "io/file_reader.hpp"
#include "../utils/logging.hpp"
#include <string>
#include <memory>
#include <functional>

namespace turbo_snail {

/**
 * @brief Slicing parameters - all configurable options in one place
 */
struct SlicingParameters {
    // Layer configuration
    double layer_height = 0.2;        // mm
    double first_layer_height = 0.3;  // mm
    bool adaptive_layers = false;
    
    // Print quality
    double line_width = 0.4;          // mm
    int perimeter_count = 2;
    double infill_density = 0.15;     // 15%
    
    // Speed settings (mm/s)
    double print_speed = 50.0;
    double perimeter_speed = 30.0;
    double first_layer_speed = 20.0;
    
    // Temperature settings (°C)
    int nozzle_temp = 210;
    int bed_temp = 60;
    
    // Advanced options
    bool ai_optimize = false;
    bool verbose_output = false;
    
    // Output settings
    std::string output_file;
    std::string printer_profile;
};

/**
 * @brief Slicing result - everything you need to know about what happened
 */
struct SlicingResult {
    bool success = false;
    std::string error_message;
    
    // Mesh information
    size_t triangle_count = 0;
    io::FileFormat input_format = io::FileFormat::UNKNOWN;
    std::string model_name;
    
    // Slicing statistics
    int layer_count = 0;
    double total_height = 0.0;
    double estimated_print_time = 0.0;  // minutes
    double filament_used = 0.0;         // meters
    
    // Quality metrics
    bool mesh_is_manifold = false;
    bool mesh_is_watertight = false;
    int mesh_issues_fixed = 0;
    
    // Output information
    std::string gcode_file;
    size_t gcode_lines = 0;
};

/**
 * @brief Progress callback - get real-time updates during slicing
 * 
 * @param stage Current processing stage (e.g., "Loading", "Slicing", "Generating G-code")
 * @param progress Progress percentage (0.0 to 1.0)
 * @param message Detailed status message
 */
using ProgressCallback = std::function<void(const std::string& stage, double progress, const std::string& message)>;

/**
 * @brief Main MakoSlicer class - Simple, powerful, maintainable
 * 
 * Usage example:
 * ```cpp
 * MakoSlicer slicer;
 * SlicingParameters params;
 * params.layer_height = 0.15;
 * params.output_file = "output.gcode";
 * 
 * auto result = slicer.slice_file("model.stl", params);
 * if (result.success) {
 *     std::cout << "Success! " << result.layer_count << " layers generated\n";
 * } else {
 *     std::cout << "Error: " << result.error_message << "\n";
 * }
 * ```
 */
class TurboSnailSlicer {
public:
    /**
     * @brief Constructor - initializes all subsystems
     */
    MakoSlicer();
    
    /**
     * @brief Destructor - clean shutdown
     */
    ~MakoSlicer();
    
    // ========================================================================
    // MAIN API - These are the functions you'll actually use
    // ========================================================================
    
    /**
     * @brief Slice a 3D model file to G-code
     * 
     * This is the main function - it does everything:
     * 1. Loads and validates the mesh
     * 2. Repairs any issues found
     * 3. Slices into layers
     * 4. Generates toolpaths
     * 5. Outputs G-code
     * 
     * @param input_file Path to STL/OBJ/3MF/etc file
     * @param params Slicing parameters
     * @param progress_callback Optional callback for progress updates
     * @return Detailed result with success/failure and statistics
     */
    SlicingResult slice_file(const std::string& input_file, 
                           const SlicingParameters& params,
                           ProgressCallback progress_callback = nullptr);
    
    /**
     * @brief Validate a file without slicing (fast check)
     * 
     * @param input_file Path to model file
     * @return Basic validation result
     */
    SlicingResult validate_file(const std::string& input_file);
    
    /**
     * @brief Get list of supported file formats
     * 
     * @return Vector of supported extensions (e.g., {"stl", "obj", "3mf"})
     */
    std::vector<std::string> get_supported_formats() const;
    
    /**
     * @brief Get version and build information
     * 
     * @return Version string with library information
     */
    std::string get_version_info() const;
    
    // ========================================================================
    // CONFIGURATION - Easy to modify behavior
    // ========================================================================
    
    /**
     * @brief Enable/disable verbose logging
     */
    void set_verbose(bool verbose);
    
    /**
     * @brief Set custom log output file
     */
    void set_log_file(const std::string& log_file);
    
    /**
     * @brief Enable/disable specific features
     */
    void enable_ai_optimization(bool enable);
    void enable_mesh_repair(bool enable);
    void enable_multithreading(bool enable);
    
private:
    // ========================================================================
    // INTERNAL IMPLEMENTATION - Hidden from users for clean API
    // ========================================================================
    
    class Impl; // Forward declaration - all implementation details hidden
    std::unique_ptr<Impl> impl_; // PIMPL idiom for clean interface
    
    utils::Logger& logger_;
    
    // Internal helper functions
    SlicingResult load_and_validate_mesh(const std::string& input_file, ProgressCallback progress);
    SlicingResult process_mesh(const geometry::Mesh& mesh, const SlicingParameters& params, ProgressCallback progress);
    SlicingResult generate_gcode(const SlicingParameters& params, ProgressCallback progress);
    
    void report_progress(ProgressCallback callback, const std::string& stage, double progress, const std::string& message);
};

// ============================================================================
// UTILITY FUNCTIONS - Standalone helpers for common tasks
// ============================================================================

/**
 * @brief Convert file format enum to human-readable string
 */
std::string format_to_string(io::FileFormat format);

/**
 * @brief Get file extension from path
 */
std::string get_file_extension(const std::string& filepath);

/**
 * @brief Check if file exists and is readable
 */
bool file_exists(const std::string& filepath);

/**
 * @brief Create default slicing parameters for a printer type
 */
SlicingParameters create_default_parameters(const std::string& printer_type = "generic");

} // namespace mako