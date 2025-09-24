/**
 * @file layer_system.hpp
 * @brief Layer Generation and Management System
 *
 * This module implements the layer generation system for TurboSnail,
 * responsible for calculating Z-heights, layer stacking, and adaptive
 * layer height optimization.
 *
 * Key Features:
 * - Precise Z-height calculation with first layer handling
 * - Adaptive layer height generation based on mesh geometry
 * - Variable layer heights for quality optimization
 * - Layer stacking and validation
 * - Memory-efficient layer storage
 */

#pragma once

#include "geometry/geometry_types.hpp"
#include "../config/gcode/print_config.hpp"
#include <chrono>
#include <vector>
#include <memory>
#include <functional>
#include <algorithm>

namespace turbo_snail {
namespace engine {

/**
 * @brief Layer height calculation strategy
 */
enum class LayerHeightStrategy {
    UNIFORM,        // Fixed layer height throughout
    ADAPTIVE,       // Variable height based on geometry
    GRADIENT,       // Gradual height transition
    QUALITY_BASED,  // Height varies based on detail requirements
    PERFORMANCE     // Optimized for print speed
};

/**
 * @brief Layer generation parameters
 */
struct LayerGenParams {
    // Basic settings
    double base_layer_height = 0.2;
    double first_layer_height = 0.3;
    double min_layer_height = 0.05;
    double max_layer_height = 0.4;

    // Adaptive settings
    LayerHeightStrategy strategy = LayerHeightStrategy::UNIFORM;
    bool enable_adaptive_layers = false;
    double adaptive_threshold = 0.1;  // mm height variation
    int detail_sensitivity = 5;        // 1-10 scale

    // Gradient settings
    bool enable_gradient_heights = false;
    double gradient_start_height = 0.1;
    double gradient_end_height = 0.3;
    double gradient_transition_layers = 20;

    // Quality settings
    bool quality_based_heights = false;
    double detail_detection_threshold = 1.0;  // mm
    double quality_height_factor = 0.8;      // Quality vs speed tradeoff

    // Performance settings
    bool optimize_for_speed = false;
    bool reduce_small_layers = true;
    double small_layer_threshold = 0.05;     // Combine layers smaller than this

    LayerGenParams() = default;
};

/**
 * @brief Layer height analysis result
 */
struct LayerAnalysis {
    double optimal_height = 0.2;
    double min_safe_height = 0.05;
    double max_safe_height = 0.4;
    double detail_complexity = 0.5;  // 0.0-1.0 scale
    double surface_area_ratio = 0.0;
    double overhang_severity = 0.0;
    bool requires_fine_detail = false;
    bool requires_adaptive_height = false;

    LayerAnalysis() : optimal_height(0.2), min_safe_height(0.05), max_safe_height(0.4),
                     detail_complexity(0.5), surface_area_ratio(0.0), overhang_severity(0.0),
                     requires_fine_detail(false), requires_adaptive_height(false) {}
};

/**
 * @brief Layer height information
 */
struct LayerHeight {
    double z_position = 0.0;
    double height = 0.2;
    int layer_index = 0;
    bool is_adaptive = false;
    bool is_first_layer = false;
    double quality_factor = 1.0;  // 0.0-1.0, higher = better quality

    LayerHeight() = default;
    LayerHeight(double z, double h, int idx, bool adaptive = false, bool first = false)
        : z_position(z), height(h), layer_index(idx), is_adaptive(adaptive), is_first_layer(first) {}
};

/**
 * @brief Layer generation result with detailed information
 */
struct LayerGenResult {
    std::vector<LayerHeight> layer_heights;
    double total_height = 0.0;
    int layer_count = 0;
    double average_height = 0.0;
    double adaptive_layers_ratio = 0.0;  // 0.0-1.0
    bool success = false;

    // Quality metrics
    double height_uniformity = 1.0;        // 0.0-1.0, higher = more uniform
    double detail_preservation = 0.0;        // 0.0-1.0, higher = better detail
    double print_time_efficiency = 0.0;     // 0.0-1.0, higher = faster

    // Statistics
    int adaptive_layer_count = 0;
    int uniform_layer_count = 0;
    double min_height_used = 0.0;
    double max_height_used = 0.0;

    LayerGenResult() : total_height(0.0), layer_count(0), average_height(0.0),
                      adaptive_layers_ratio(0.0), height_uniformity(1.0),
                      detail_preservation(0.0), print_time_efficiency(0.0),
                      adaptive_layer_count(0), uniform_layer_count(0),
                      min_height_used(0.0), max_height_used(0.0) {}
};

/**
 * @brief Progressive layer generation for large meshes
 */
struct ProgressiveLayerGen {
    int batch_size = 1000;           // Process layers in batches
    bool enable_streaming = false;    // Stream layers as they're generated
    double progress_interval = 0.1;   // Progress update interval
    bool cache_intermediate = true;   // Cache intermediate results

    ProgressiveLayerGen() = default;
};

/**
 * @brief Layer System for TurboSnail
 *
 * This class handles all layer generation and management operations,
 * from basic uniform layering to advanced adaptive height generation.
 */
class LayerSystem {
public:
    explicit LayerSystem(const LayerGenParams& params = LayerGenParams());
    ~LayerSystem();

    // Main layer generation methods
    LayerGenResult generate_layers(const geometry::Mesh& mesh,
                                 const config::PrintConfig& config);

    LayerGenResult generate_adaptive_layers(const geometry::Mesh& mesh,
                                          const config::PrintConfig& config);

    LayerGenResult generate_quality_layers(const geometry::Mesh& mesh,
                                         const config::PrintConfig& config);

    // Custom layer height generation
    LayerGenResult generate_custom_heights(const geometry::Mesh& mesh,
                                         const std::vector<double>& custom_heights);

    // Layer analysis and optimization
    LayerAnalysis analyze_mesh_for_layering(const geometry::Mesh& mesh,
                                          const config::PrintConfig& config) const;

    std::vector<LayerHeight> optimize_layer_heights(const std::vector<LayerHeight>& initial_heights,
                                                   const geometry::Mesh& mesh) const;

    // Progressive generation for large meshes
    void generate_layers_progressive(const geometry::Mesh& mesh,
                                    const config::PrintConfig& config,
                                    const ProgressiveLayerGen& progress_params,
                                    std::function<void(const LayerGenResult&)> callback);

    // Configuration and control
    void set_params(const LayerGenParams& params);
    const LayerGenParams& get_params() const;
    void set_progress_callback(std::function<void(double)> callback);

    // Validation and quality control
    bool validate_layer_heights(const std::vector<LayerHeight>& layer_heights) const;
    std::vector<std::string> get_layer_warnings(const LayerGenResult& result) const;

    // Utility methods
    std::vector<double> extract_z_heights(const std::vector<LayerHeight>& layer_heights) const;
    std::vector<double> extract_layer_heights(const std::vector<LayerHeight>& layer_heights) const;
    double calculate_total_height(const std::vector<LayerHeight>& layer_heights) const;

    // Performance optimization
    void enable_memory_optimization(bool enable);
    size_t get_memory_usage() const;
    void clear_cache();

private:
    // Core layer generation algorithms
    std::vector<LayerHeight> generate_uniform_layers(const geometry::Mesh& mesh,
                                                    double layer_height,
                                                    double first_layer_height);

    std::vector<LayerHeight> generate_adaptive_heights(const geometry::Mesh& mesh,
                                                       const config::PrintConfig& config);

    std::vector<LayerHeight> generate_gradient_heights(const geometry::Mesh& mesh,
                                                      double start_height,
                                                      double end_height,
                                                      int transition_layers);

    std::vector<LayerHeight> generate_quality_based_heights(const geometry::Mesh& mesh,
                                                           const config::PrintConfig& config);

    // Mesh analysis for adaptive layering
    double calculate_mesh_complexity(const geometry::Mesh& mesh) const;
    double calculate_optimal_layer_height(double complexity, const config::PrintConfig& config) const;
    std::vector<double> detect_detail_regions(const geometry::Mesh& mesh, double threshold) const;

    // Adaptive layer height calculation
    double calculate_adaptive_height(double z_position, const geometry::Mesh& mesh,
                                    const config::PrintConfig& config) const;

    std::vector<double> analyze_surface_variation(const geometry::Mesh& mesh, double z_position) const;
    double calculate_detail_score(double z_position, const geometry::Mesh& mesh) const;

    // Layer optimization
    std::vector<LayerHeight> optimize_layer_sequence(const std::vector<LayerHeight>& layer_heights) const;
    std::vector<LayerHeight> merge_small_layers(const std::vector<LayerHeight>& layer_heights,
                                               double threshold) const;

    // Quality validation
    void validate_layer_sequence(std::vector<LayerHeight>& layer_heights) const;
    void calculate_quality_metrics(LayerGenResult& result) const;
    double calculate_height_variance(const std::vector<LayerHeight>& layer_heights) const;

    // Performance optimization
    void setup_optimizations();
    void optimize_for_large_mesh(const geometry::Mesh& mesh);

    // Progress tracking
    void update_progress(double progress);
    void start_generation_timer();
    double get_generation_time() const;

    // Member variables
    LayerGenParams params_;
    std::function<void(double)> progress_callback_;

    // Performance tracking
    mutable struct {
        double total_generation_time = 0.0;
        size_t layers_generated = 0;
        size_t mesh_analyses_performed = 0;
        size_t optimization_passes = 0;
    } performance_stats_;

    // Cache for mesh analysis results
    struct MeshAnalysisCache {
        geometry::Mesh cached_mesh;
        double cached_complexity = 0.0;
        std::vector<double> cached_detail_regions;
        bool is_valid = false;
    };

    MeshAnalysisCache analysis_cache_;

    // Utility methods
    bool validate_mesh(const geometry::Mesh& mesh) const;
    bool validate_config(const config::PrintConfig& config) const;
    double calculate_mesh_bounds(const geometry::Mesh& mesh) const;
    std::vector<LayerHeight> post_process_layers(std::vector<LayerHeight> layer_heights) const;

    // Helper functions
    double calculate_surface_area_at_z(const geometry::Mesh& mesh, double z_position) const;
    double calculate_overhang_severity(const geometry::Mesh& mesh, double z_position) const;
    bool is_detail_region(const geometry::Mesh& mesh, double z_position, double threshold) const;

    // Timer for performance tracking
    std::chrono::high_resolution_clock::time_point generation_start_time_;
};

/**
 * @brief Factory functions for common layer configurations
 */
LayerGenParams create_quality_layer_params();
LayerGenParams create_speed_layer_params();
LayerGenParams create_balanced_layer_params();
LayerGenParams create_adaptive_layer_params();
LayerGenParams create_fine_detail_params();

/**
 * @brief Utility functions for layer analysis
 */
double estimate_optimal_layer_count(const geometry::Mesh& mesh, const config::PrintConfig& config);
double calculate_layer_efficiency(const std::vector<LayerHeight>& layer_heights);
std::vector<LayerHeight> smooth_layer_transitions(const std::vector<LayerHeight>& layer_heights,
                                                 double smoothing_factor = 0.3);
bool validate_layer_configuration(const LayerGenParams& params);

} // namespace engine
} // namespace turbo_snail