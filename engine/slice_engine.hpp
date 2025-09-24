/**
 * @file slice_engine.hpp
 * @brief Core Slicing Engine for TurboSnail
 *
 * This module implements the main slicing pipeline that orchestrates all
 * slicing operations from mesh loading to G-code generation.
 *
 * Key Features:
 * - Layer generation with adaptive height support
 * - Mesh-plane intersection integration
 * - Path planning with perimeter and infill generation
 * - Support structure generation
 * - Progress tracking and performance optimization
 * - Integration with PrintConfig system
 */

#pragma once

#include "geometry/geometry_types.hpp"
#include "../config/gcode/print_config.hpp"
#include "slicing/mesh_plane_intersection.hpp"
#include "algorithms/professional_perimeter_generator.hpp"
#include "algorithms/advanced_infill_generator.hpp"
#include "../toolpath/support_generator.hpp"
#include "algorithms/adaptive_layer_generator.hpp"
#include "algorithms/vase_mode_generator.hpp"
#include "algorithms/ironing_generator.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace engine {

/**
 * @brief Slicing layer with complete geometric and toolpath information
 */
struct SliceLayer {
    double z_height = 0.0;
    double layer_height = 0.2;
    int layer_index = 0;

    // Raw geometric data from intersection
    geometry::Polygons raw_contours;

    // Processed geometric data
    geometry::Polygons perimeters;
    geometry::Polygons infill_areas;
    geometry::Polygons support_areas;

    // Toolpath data
    std::vector<geometry::ToolPath> perimeter_toolpaths;
    std::vector<geometry::ToolPath> infill_toolpaths;
    std::vector<geometry::ToolPath> support_toolpaths;

    // Support structure data
    bool has_support = false;
    geometry::Polygons support_interfaces;
    geometry::Polygons support_roofs;
    geometry::Polygons support_floors;

    // Quality and statistics
    double contour_area = 0.0;
    double infill_area = 0.0;
    double support_area = 0.0;
    double estimated_print_time = 0.0;
    double estimated_material_usage = 0.0;

    // Layer-specific settings
    bool is_first_layer = false;
    double adjusted_line_width = 0.4;
    double adjusted_speed_factor = 1.0;

    SliceLayer() = default;
    SliceLayer(double z, double height, int index)
        : z_height(z), layer_height(height), layer_index(index) {}
};

/**
 * @brief Complete slicing result
 */
struct SliceResult {
    std::vector<SliceLayer> layers;

    // Overall statistics
    double total_print_time = 0.0;
    double total_material_usage = 0.0;
    int total_layers = 0;
    double total_height = 0.0;

    // Performance metrics
    double slicing_time = 0.0;
    double intersection_time = 0.0;
    double perimeter_time = 0.0;
    double infill_time = 0.0;
    double support_time = 0.0;

    // Quality metrics
    double geometric_accuracy = 0.0;
    double path_quality_score = 0.0;
    double support_efficiency = 0.0;

    // Success status
    bool success = false;
    std::string error_message;

    SliceResult() : total_print_time(0.0), total_material_usage(0.0),
                   total_layers(0), total_height(0.0), slicing_time(0.0),
                   intersection_time(0.0), perimeter_time(0.0), infill_time(0.0),
                   support_time(0.0), geometric_accuracy(0.0), path_quality_score(0.0),
                   support_efficiency(0.0), success(false) {}
};

/**
 * @brief Slicing engine configuration
 */
struct SliceEngineConfig {
    // Performance settings
    bool use_parallel_processing = true;
    int max_threads = 4;
    bool enable_gpu_acceleration = false;

    // Quality settings
    double geometric_tolerance = 1e-6;
    double min_feature_size = 0.1;
    bool enable_quality_validation = true;

    // Memory management
    size_t max_memory_usage_mb = 2048;
    bool enable_memory_optimization = true;

    // Progress tracking
    bool enable_progress_tracking = true;
    double progress_update_interval = 0.1; // seconds

    // Debug and logging
    bool enable_debug_output = false;
    bool enable_detailed_logging = false;
    std::string log_file_path = "turbo_snail_slicing.log";

    SliceEngineConfig() = default;
};

/**
 * @brief Progress callback for slicing operations
 */
using ProgressCallback = std::function<void(double progress, const std::string& stage)>;

/**
 * @brief Core Slicing Engine for TurboSnail
 *
 * This class orchestrates the entire slicing pipeline from mesh input
 * to layered geometric output ready for G-code generation.
 */
class SliceEngine {
public:
    explicit SliceEngine(const SliceEngineConfig& config = SliceEngineConfig());
    ~SliceEngine();

    // Main slicing interface
    SliceResult slice_mesh(const geometry::Mesh& mesh,
                          const config::PrintConfig& print_config);

    // Advanced slicing with custom layer heights
    SliceResult slice_mesh_custom_heights(const geometry::Mesh& mesh,
                                         const config::PrintConfig& print_config,
                                         const std::vector<double>& custom_heights);

    // Progressive slicing for large meshes
    SliceResult slice_mesh_progressive(const geometry::Mesh& mesh,
                                      const config::PrintConfig& print_config,
                                      int batch_size = 1000);

    // Configuration and control
    void set_config(const SliceEngineConfig& config);
    const SliceEngineConfig& get_config() const;
    void set_progress_callback(ProgressCallback callback);

    // Quality analysis and validation
    bool validate_slice_result(const SliceResult& result) const;
    std::vector<std::string> get_quality_warnings(const SliceResult& result) const;

    // Performance statistics
    void print_performance_report(const SliceResult& result) const;
    std::string get_performance_stats() const;

    // Mesh analysis utilities
    double estimate_mesh_complexity(const geometry::Mesh& mesh) const;
    std::vector<double> analyze_optimal_layer_heights(const geometry::Mesh& mesh,
                                                     const config::PrintConfig& config) const;

    // Vase Mode special slicing
    SliceResult slice_mesh_vase_mode(const geometry::Mesh& mesh,
                                    const config::PrintConfig& print_config);

    bool validate_vase_mode_compatibility(const geometry::Mesh& mesh,
                                          const config::PrintConfig& config) const;

    // Support structure analysis
    bool analyze_support_requirements(const geometry::Mesh& mesh,
                                   const config::PrintConfig& config,
                                   std::vector<double>& support_angles) const;

    // Memory management
    void clear_cache();
    size_t get_memory_usage() const;
    void optimize_memory_usage();

    // Ironing surface finishing
    std::vector<SliceLayer> apply_ironing_to_slice_layers(
        const std::vector<SliceLayer>& layers,
        const config::PrintConfig& print_config);

private:
    // Core slicing pipeline
    std::vector<double> generate_layer_heights(const geometry::Mesh& mesh,
                                              const config::PrintConfig& config);

    // Uniform layer height generation (simplified)
    std::vector<double> generate_uniform_layer_heights(const geometry::Mesh& mesh, const config::PrintConfig& config);

    std::vector<SliceLayer> generate_raw_layers(const geometry::Mesh& mesh,
                                               const std::vector<double>& layer_heights,
                                               const config::PrintConfig& config);

    std::vector<SliceLayer> process_layer_contours(std::vector<SliceLayer>& raw_layers,
                                                  const config::PrintConfig& config);

    std::vector<SliceLayer> generate_toolpaths(std::vector<SliceLayer>& processed_layers,
                                              const config::PrintConfig& config);

    std::vector<SliceLayer> generate_supports(std::vector<SliceLayer>& toolpath_layers,
                                             const config::PrintConfig& config);

    // Layer generation algorithms
    SliceLayer generate_single_layer(const geometry::Mesh& mesh,
                                   double z_height,
                                   double layer_height,
                                   int layer_index,
                                   const config::PrintConfig& config);

    // Adaptive layer generation
    std::vector<double> generate_adaptive_layer_heights(const geometry::Mesh& mesh,
                                                       const config::PrintConfig& config);

    // Vase Mode implementation
    SliceResult generate_vase_mode_result(const geometry::Mesh& mesh,
                                         const config::PrintConfig& config);

    std::vector<std::shared_ptr<Toolpath>> generate_vase_toolpaths(const geometry::Mesh& mesh,
                                                                    const VaseModeGenerator::VaseModeConfig& vase_config);

    // Mesh-plane integration
    geometry::Polygons intersect_mesh_at_height(const geometry::Mesh& mesh,
                                              double z_height,
                                              const config::PrintConfig& config);

    // Simple mesh-plane intersection (fallback implementation)
    geometry::Polygons intersect_mesh_at_height_simple(const geometry::Mesh& mesh, double z_height);
    geometry::Polygon intersect_triangle_with_plane(const geometry::Triangle& triangle, double z_height);

    // Perimeter generation
    geometry::Polygons generate_layer_perimeters(const geometry::Polygons& contours,
                                               const SliceLayer& layer,
                                               const config::PrintConfig& config);

    // Infill generation
    geometry::Polygons generate_layer_infill(const geometry::Polygons& boundaries,
                                          const SliceLayer& layer,
                                          const config::PrintConfig& config);

    // Support generation
    geometry::Polygons generate_layer_supports(const SliceLayer& layer,
                                            const std::vector<SliceLayer>& all_layers,
                                            const config::PrintConfig& config);

    // Quality analysis and optimization
    void optimize_layer_order(std::vector<SliceLayer>& layers);
    void validate_layer_integrity(SliceLayer& layer) const;
    void calculate_layer_statistics(SliceLayer& layer) const;

    // Performance optimization
    void setup_parallel_processing();
    void setup_gpu_acceleration();
    void optimize_memory_for_large_mesh(const geometry::Mesh& mesh);

    // Progress tracking
    void update_progress(double progress, const std::string& stage);
    void start_performance_timer();
    double get_elapsed_time() const;

    // Member variables
    SliceEngineConfig config_;
    ProgressCallback progress_callback_;

    // Algorithm instances
    std::unique_ptr<geometry::MeshPlaneIntersector> mesh_intersector_;
    std::unique_ptr<algorithms::ProfessionalPerimeterGenerator> perimeter_generator_;
    std::unique_ptr<algorithms::AdvancedInfillGenerator> infill_generator_;
    std::unique_ptr<algorithms::SupportGenerator> support_generator_;
    std::unique_ptr<algorithms::AdaptiveLayerGenerator> adaptive_layer_generator_;
    std::unique_ptr<algorithms::VaseModeGenerator> vase_mode_generator_;
    std::unique_ptr<algorithms::IroningGenerator> ironing_generator_;

    // Performance tracking
    mutable struct {
        double total_slicing_time = 0.0;
        double intersection_time = 0.0;
        double perimeter_time = 0.0;
        double infill_time = 0.0;
        double support_time = 0.0;
        size_t total_triangles_processed = 0;
        size_t total_layers_generated = 0;
        size_t memory_peak_usage = 0;
    } performance_stats_;

    // Cache and optimization
    struct LayerCache {
        std::vector<double> cached_heights;
        std::vector<SliceLayer> cached_layers;
        geometry::Mesh cached_mesh;
        config::PrintConfig cached_config;
        bool is_valid = false;
    };

    LayerCache layer_cache_;

    // Threading and parallel processing
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> stop_workers_{false};
    std::mutex cache_mutex_;

    // Utility methods
    bool validate_mesh(const geometry::Mesh& mesh) const;
    bool validate_config(const config::PrintConfig& config) const;
    void log_error(const std::string& message) const;
    void log_info(const std::string& message) const;
    void log_debug(const std::string& message) const;

    // Timer for performance tracking
    std::chrono::high_resolution_clock::time_point start_time_;
};

/**
 * @brief Factory functions for common slicing configurations
 */
SliceEngineConfig create_quality_slice_config();
SliceEngineConfig create_speed_slice_config();
SliceEngineConfig create_balanced_slice_config();
SliceEngineConfig create_memory_optimized_config();

/**
 * @brief Utility functions for slicing analysis
 */
double estimate_slice_time(const geometry::Mesh& mesh, const config::PrintConfig& config);
size_t estimate_layer_count(const geometry::Mesh& mesh, const config::PrintConfig& config);
double estimate_memory_usage(const geometry::Mesh& mesh, const config::PrintConfig& config);
bool validate_slice_config(const SliceEngineConfig& config);

} // namespace engine
} // namespace turbo_snail