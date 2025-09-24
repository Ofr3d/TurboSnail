/**
 * @file slicing_pipeline.hpp
 * @brief Unified Slicing Pipeline
 *
 * Complete end-to-end slicing pipeline that integrates all core algorithms:
 * mesh loading, intersection, layer generation, toolpath planning, and G-code generation.
 */

#pragma once

#include "geometry_types.hpp"
#include "slicing/mesh_plane_intersection.hpp"
#include "layer_generator.hpp"
#include "toolpath_planner.hpp"
#include "gcode_generator.hpp"
#include <memory>
#include <functional>
#include <unordered_map>
#include <string>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Slicing job configuration
 */
struct SlicingConfig {
    // Input/Output
    std::string input_file;                   // Input 3D model file
    std::string output_file;                  // Output G-code file
    std::string output_format = "gcode";      // Output format

    // Layer settings
    double layer_height = 0.2;                // Layer height (mm)
    double first_layer_height = 0.3;          // First layer height (mm)
    bool variable_layer_height = false;       // Enable adaptive layer heights

    // Quality settings
    enum class QualityPreset {
        DRAFT,
        STANDARD,
        QUALITY,
        HIGH_QUALITY,
        CUSTOM
    } quality_preset = QualityPreset::STANDARD;

    // Printer and material
    std::string printer_profile = "generic_marlin";
    std::string material_profile = "pla";

    // Performance options
    bool use_spatial_acceleration = true;     // Use spatial indexing
    bool parallel_processing = true;          // Multi-threaded processing
    int max_threads = 8;                     // Maximum threads
    bool cache_intermediate_results = true;    // Cache intermediate results

    // Advanced options
    bool generate_support = false;            // Generate support structures
    bool detect_thin_walls = true;             // Detect thin walls
    bool optimize_toolpaths = true;            // Optimize toolpath order
    bool validate_output = true;               // Validate final G-code

    // Progress and logging
    bool show_progress = true;                 // Show progress during slicing
    bool generate_statistics = true;          // Generate print statistics
    std::string log_level = "info";           // Log level (debug, info, warn, error)
};

/**
 * @brief Slicing job result
 */
struct SlicingResult {
    bool success = false;                      // Whether slicing succeeded
    std::string error_message;                 // Error message if failed

    // Output data
    std::string gcode_text;                    // Generated G-code text
    std::vector<Layer> layers;                 // Generated layers
    std::vector<LayerToolpath> toolpaths;      // Generated toolpaths

    // Print statistics
    double total_layers = 0;                   // Total number of layers
    double total_print_time = 0.0;             // Estimated print time (seconds)
    double total_filament_used = 0.0;          // Total filament used (mm)
    double total_material_volume = 0.0;        // Total material volume (mm³)
    double model_weight = 0.0;                 // Estimated model weight (grams)

    // Quality metrics
    double average_layer_time = 0.0;           // Average time per layer
    double longest_layer_time = 0.0;           // Longest layer time
    double shortest_layer_time = 0.0;          // Shortest layer time
    int retraction_count = 0;                   // Number of retractions

    // Performance metrics
    double processing_time = 0.0;              // Total slicing time (seconds)
    size_t memory_used_mb = 0;                 // Memory used during slicing (MB)
    size_t triangles_processed = 0;            // Number of triangles processed
    double intersection_time = 0.0;            // Time for mesh intersection
    double layer_generation_time = 0.0;         // Time for layer generation
    double toolpath_planning_time = 0.0;       // Time for toolpath planning
    double gcode_generation_time = 0.0;        // Time for G-code generation

    // Validation results
    bool is_valid = true;                      // Output is valid
    std::vector<std::string> warnings;         // Warnings generated
    std::vector<std::string> errors;           // Errors encountered

    // File information
    std::string input_filename;                // Input file name
    std::string output_filename;               // Output file name
    std::string file_format;                    // Input file format
    size_t file_size_bytes = 0;                // Input file size (bytes)
};

/**
 * @brief Progress information during slicing
 */
struct SlicingProgress {
    double overall_progress = 0.0;             // Overall progress (0.0-1.0)
    double mesh_loading_progress = 0.0;        // Mesh loading progress
    double intersection_progress = 0.0;       // Mesh intersection progress
    double layer_generation_progress = 0.0;    // Layer generation progress
    double toolpath_planning_progress = 0.0;   // Toolpath planning progress
    double gcode_generation_progress = 0.0;    // G-code generation progress

    std::string current_stage;                  // Current stage name
    std::string status_message;                 // Status message
    double stage_progress = 0.0;               // Current stage progress

    // Performance information
    double elapsed_time = 0.0;                 // Elapsed time (seconds)
    double estimated_remaining_time = 0.0;     // Estimated remaining time (seconds)
    size_t memory_used_mb = 0;                 // Current memory usage (MB)
    size_t triangles_processed = 0;            // Triangles processed so far

    SlicingProgress() : current_stage("Initializing"), status_message("Starting...") {}
};

/**
 * @brief Unified Slicing Pipeline
 *
 * Complete end-to-end slicing system that takes a 3D model and produces
 * printer-ready G-code with comprehensive error handling and progress reporting.
 */
class SlicingPipeline {
public:
    /**
     * @brief Constructor
     */
    SlicingPipeline();

    /**
     * @brief Destructor
     */
    ~SlicingPipeline();

    /**
     * @brief Slice a 3D model file
     * @param config Slicing configuration
     * @return Complete slicing result
     */
    SlicingResult slice_file(const SlicingConfig& config);

    /**
     * @brief Slice a mesh directly
     * @param mesh Input mesh
     * @param config Slicing configuration
     * @return Complete slicing result
     */
    SlicingResult slice_mesh(const Mesh& mesh, const SlicingConfig& config);

    /**
     * @brief Slice with custom layers
     * @param intersections Pre-computed mesh intersections
     * @param config Slicing configuration
     * @return Complete slicing result
     */
    SlicingResult slice_from_intersections(const std::vector<SliceIntersectionResult>& intersections,
                                           const std::vector<double>& z_heights,
                                           const SlicingConfig& config);

    /**
     * @brief Set progress callback
     * @param callback Function called with progress updates
     */
    void set_progress_callback(std::function<void(const SlicingProgress&)> callback);

    /**
     * @brief Register custom printer profile
     * @param profile Printer profile to register
     */
    void register_printer_profile(const PrinterProfile& profile);

    /**
     * @brief Register custom material profile
     * @param profile Material profile to register
     */
    void register_material_profile(const MaterialProfile& profile);

    /**
     * @brief Get supported file formats
     * @return Vector of supported file extensions
     */
    std::vector<std::string> get_supported_formats() const;

    /**
     * @brief Validate configuration
     * @param config Configuration to validate
     * @return True if configuration is valid
     */
    bool validate_config(const SlicingConfig& config) const;

    /**
     * @brief Get system capabilities
     * @return System capability information
     */
    std::string get_system_info() const;

private:
    // Pipeline stages
    SlicingResult run_pipeline_stages(const Mesh& mesh, const SlicingConfig& config);
    std::vector<SliceIntersectionResult> run_mesh_intersection(const Mesh& mesh, const SlicingConfig& config);
    std::vector<Layer> run_layer_generation(const std::vector<SliceIntersectionResult>& intersections,
                                            const std::vector<double>& z_heights,
                                            const SlicingConfig& config);
    std::vector<LayerToolpath> run_toolpath_planning(const std::vector<Layer>& layers,
                                                      const SlicingConfig& config);
    std::string run_gcode_generation(const std::vector<LayerToolpath>& toolpaths,
                                   const SlicingConfig& config);

    // Configuration conversion
    IntersectionParameters convert_to_intersection_params(const SlicingConfig& config) const;
    LayerGenerationParameters convert_to_layer_params(const SlicingConfig& config) const;
    ToolpathParameters convert_to_toolpath_params(const SlicingConfig& config) const;
    PrintSettings convert_to_print_settings(const SlicingConfig& config) const;
    PrinterProfile get_printer_profile(const std::string& name) const;
    MaterialProfile get_material_profile(const std::string& name) const;

    // Progress management
    void update_progress(const SlicingProgress& progress);
    void update_stage_progress(const std::string& stage, double progress, const std::string& message = "");
    void start_timing_stage(const std::string& stage);
    void end_timing_stage(const std::string& stage, double& output_time);

    // Error handling and validation
    void validate_mesh(const Mesh& mesh, SlicingResult& result) const;
    void validate_intersections(const std::vector<SliceIntersectionResult>& intersections,
                                SlicingResult& result) const;
    void validate_layers(const std::vector<Layer>& layers, SlicingResult& result) const;
    void validate_toolpaths(const std::vector<LayerToolpath>& toolpaths, SlicingResult& result) const;
    void validate_gcode(const std::string& gcode, SlicingResult& result) const;

    // Statistics calculation
    void calculate_statistics(SlicingResult& result,
                            const std::vector<Layer>& layers,
                            const std::vector<LayerToolpath>& toolpaths,
                            const PrinterProfile& printer,
                            const MaterialProfile& material) const;

    // File I/O
    Mesh load_mesh_from_file(const std::string& filename, SlicingResult& result);
    bool save_gcode_to_file(const std::string& filename, const std::string& gcode, SlicingResult& result);

    // Memory management
    size_t get_current_memory_usage() const;
    void cleanup_resources();

    // Progress tracking
    std::function<void(const SlicingProgress&)> progress_callback_;
    SlicingProgress current_progress_;
    std::chrono::steady_clock::time_point start_time_;

    // Timing data
    struct TimingData {
        std::chrono::steady_clock::time_point start_time;
        double elapsed_seconds = 0.0;
    };

    std::unordered_map<std::string, TimingData> timing_data_;

    // Algorithm instances
    std::unique_ptr<MeshPlaneIntersector> mesh_intersector_;
    std::unique_ptr<LayerGenerator> layer_generator_;
    std::unique_ptr<ToolpathPlanner> toolpath_planner_;
    std::unique_ptr<GCodeGenerator> gcode_generator_;

    // Profile management
    std::unordered_map<std::string, PrinterProfile> printer_profiles_;
    std::unordered_map<std::string, MaterialProfile> material_profiles_;

    // Resource management
    bool initialized_ = false;
    size_t peak_memory_usage_ = 0;
};

/**
 * @brief Convenience functions for common slicing operations
 */

/**
 * @brief Quick slice with default settings
 * @param input_file Input 3D model file
 * @param output_file Output G-code file
 * @return True if slicing succeeded
 */
bool quick_slice(const std::string& input_file, const std::string& output_file);

/**
 * @brief Slice with quality preset
 * @param input_file Input 3D model file
 * @param output_file Output G-code file
 * @param quality Quality preset
 * @return True if slicing succeeded
 */
bool slice_with_quality(const std::string& input_file,
                        const std::string& output_file,
                        SlicingConfig::QualityPreset quality);

/**
 * @brief Slice with custom settings
 * @param config Complete slicing configuration
 * @return Slicing result with full details
 */
SlicingResult slice_with_config(const SlicingConfig& config);

/**
 * @brief Estimate print time from file
 * @param input_file Input 3D model file
 * @return Estimated print time in seconds
 */
double estimate_print_time(const std::string& input_file);

/**
 * @brief Analyze model for slicing
 * @param input_file Input 3D model file
 * @return Analysis result with model information
 */
SlicingResult analyze_model(const std::string& input_file);

} // namespace geometry
} // namespace turbo_snail