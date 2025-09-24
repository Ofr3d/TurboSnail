/**
 * @file advanced_layer_generator.hpp
 * @brief Industrial-grade adaptive layer generation system
 *
 * This module implements advanced layer generation algorithms including:
 * - Adaptive layer heights based on geometry complexity
 * - Variable layer thickness optimization
 * - Flat surface detection and layer placement
 * - Overhang and bridge handling
 * - Surface quality optimization
 */

#ifndef ADVANCED_LAYER_GENERATOR_HPP
#define ADVANCED_LAYER_GENERATOR_HPP

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include "../gpu/opencl_acceleration_system.hpp"
#include "../slice_engine.hpp"
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <queue>
#include <future>
#include <vector>
#include <memory>
#include <vector>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Configuration for advanced layer generation
 */
struct AdvancedLayerConfig {
    // Adaptive layer height parameters
    double min_layer_height = 0.05;      // Minimum layer height (mm)
    double max_layer_height = 0.32;      // Maximum layer height (mm)
    double base_layer_height = 0.20;     // Base layer height (mm)

    // Surface quality parameters
    double surface_angle_threshold = 45.0;  // Angle for surface detection (degrees)
    double detail_height_threshold = 0.10;   // Height for detail layers (mm)
    double flat_surface_tolerance = 0.02;   // Tolerance for flat surface detection (mm)

    // Overhang handling
    double overhang_angle_threshold = 60.0;  // Maximum overhang without support (degrees)
    double bridge_layer_height = 0.08;      // Layer height for bridges (mm)
    bool enable_adaptive_bridges = true;    // Enable adaptive bridge layer heights

    // Performance settings
    bool enable_adaptive_heights = true;     // Enable adaptive layer heights
    bool enable_surface_detection = true;   // Enable flat surface detection
    bool enable_overhang_detection = true;  // Enable overhang detection
    bool use_gpu_acceleration = false;      // Use GPU for calculations
    int max_threads = 4;                     // Maximum threads for parallel processing

    // Quality optimization
    bool minimize_layer_transitions = true;   // Minimize layer height changes
    bool smooth_height_transitions = true;    // Smooth transitions between layer heights
    double max_height_change_rate = 0.5;     // Maximum rate of height change
};

/**
 * @brief Layer height analysis result
 */
struct LayerHeightAnalysis {
    double optimal_height;
    double surface_complexity;
    double overhang_risk;
    double bridge_requirement;
    bool is_surface_layer;
    bool is_bridge_layer;
    bool requires_fine_detail;

    LayerHeightAnalysis() : optimal_height(0.2), surface_complexity(0.0),
                           overhang_risk(0.0), bridge_requirement(0.0),
                           is_surface_layer(false), is_bridge_layer(false),
                           requires_fine_detail(false) {}
};

/**
 * @brief Adaptive layer generation result
 */
struct AdaptiveLayerResult {
    std::vector<double> layer_heights;
    std::vector<double> layer_z_positions;
    std::vector<LayerHeightAnalysis> layer_analyses;
    double total_height;
    int layer_count;
    double adaptation_score;  // 0.0-1.0, higher is better adaptation
    double generation_time_ms;

    AdaptiveLayerResult() : total_height(0.0), layer_count(0),
                          adaptation_score(0.0), generation_time_ms(0.0) {}
};

/**
 * @brief Industrial-grade advanced layer generator
 *
 * This class implements sophisticated layer generation algorithms that
 * optimize layer heights based on geometry complexity, surface quality,
 * and printability constraints.
 */
class AdvancedLayerGenerator {
public:
    explicit AdvancedLayerGenerator(const AdvancedLayerConfig& config = AdvancedLayerConfig());
    ~AdvancedLayerGenerator();

    // Main generation methods
    AdaptiveLayerResult generate_adaptive_layers(
        const geometry::Mesh& mesh,
        double total_height = 0.0
    );

    std::vector<double> optimize_layer_heights(
        const geometry::Mesh& mesh,
        const std::vector<double>& initial_heights
    );

    // Analysis methods
    LayerHeightAnalysis analyze_layer_requirements(
        const geometry::Mesh& mesh,
        double z_position,
        double layer_height
    );

    std::vector<double> detect_surface_layers(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_positions
    );

    std::vector<double> detect_bridge_layers(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_positions
    );

    // Utility methods
    void set_progress_callback(std::function<void(double)> callback);
    void set_config(const AdvancedLayerConfig& config);
    const AdvancedLayerConfig& get_config() const;

    // Statistics and debugging
    void print_generation_report(const AdaptiveLayerResult& result) const;
    std::string get_algorithm_stats() const;

private:
    // Core algorithms
    std::vector<double> calculate_initial_layer_heights(
        const geometry::Mesh& mesh,
        double total_height
    );

    std::vector<LayerHeightAnalysis> analyze_all_layers(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_positions
    );

    std::vector<double> optimize_height_transitions(
        const std::vector<double>& initial_heights,
        const std::vector<LayerHeightAnalysis>& analyses
    );

    // Surface and geometry analysis
    double calculate_surface_complexity(
        const geometry::Mesh& mesh,
        double z_position,
        double analysis_range
    );

    double calculate_overhang_risk(
        const geometry::Mesh& mesh,
        double z_position,
        double layer_height
    );

    double calculate_bridge_requirement(
        const geometry::Mesh& mesh,
        double z_position,
        double layer_height
    );

    bool is_flat_surface_region(
        const geometry::Mesh& mesh,
        double z_position,
        double tolerance
    );

    // Height optimization
    double calculate_optimal_height(
        const LayerHeightAnalysis& analysis,
        const AdvancedLayerConfig& config
    );

    std::vector<double> smooth_height_progression(
        const std::vector<double>& heights,
        const AdvancedLayerConfig& config
    );

    // Helper methods for layer processing
    geometry::Polygons intersect_mesh_at_height_simple(
        const geometry::Mesh& mesh,
        double z_height
    );

    geometry::Polygons generate_layer_perimeters(
        const geometry::Polygons& contours,
        const engine::SliceLayer& layer,
        const config::PrintConfig& config
    );

    geometry::Polygons generate_layer_infill(
        const geometry::Polygons& boundaries,
        const engine::SliceLayer& layer,
        const config::PrintConfig& config
    );

    void calculate_layer_statistics(engine::SliceLayer& layer) const;
    void validate_layer_integrity(engine::SliceLayer& layer) const;

    // Logging utilities
    void log_error(const std::string& message) const;
    void log_info(const std::string& message) const;
    void log_debug(const std::string& message) const;

    // GPU acceleration methods (if available)
    void initialize_gpu_acceleration();
    void shutdown_gpu_acceleration();
    bool gpu_analysis_available() const;

    // Parallel processing system
    void analyze_layers_parallel(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_positions,
        std::vector<LayerHeightAnalysis>& analyses
    );

    void generate_layers_parallel(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights,
        std::vector<engine::SliceLayer>& layers
    );

    void process_layers_parallel(
        std::vector<engine::SliceLayer>& layers,
        const config::PrintConfig& config
    );

    // GPU-accelerated batch processing
    void analyze_layers_gpu_batch(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_positions,
        std::vector<LayerHeightAnalysis>& analyses
    );

    void generate_layers_gpu_batch(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights,
        std::vector<engine::SliceLayer>& layers
    );

    // Member variables
    AdvancedLayerConfig config_;
    std::function<void(double)> progress_callback_;

    // Performance tracking
    mutable struct {
        size_t layers_analyzed = 0;
        size_t surface_detections = 0;
        size_t bridge_detections = 0;
        double total_analysis_time = 0.0;
        double optimization_time = 0.0;
    } stats_;

    // GPU resources (if enabled)
    std::unique_ptr<gpu::OpenCLAccelerationSystem> opencl_system_;
    bool gpu_initialized_ = false;

    // Parallel processing resources
    mutable std::mutex processing_mutex_;
    std::condition_variable processing_cv_;
    std::atomic<bool> stop_processing_{false};

    // Thread pool for parallel processing
    std::vector<std::thread> worker_threads_;
    std::queue<std::function<void()>> task_queue_;
    mutable std::mutex queue_mutex_;

    // Performance tracking for parallel operations
    mutable struct {
        size_t parallel_layers_generated = 0;
        size_t gpu_batches_processed = 0;
        double total_parallel_time = 0.0;
        double gpu_processing_time = 0.0;
        size_t cache_hits = 0;
        size_t cache_misses = 0;
    } parallel_stats_;

    // Thread pool management
    void initialize_thread_pool(int num_threads);
    void shutdown_thread_pool();
    void worker_loop();
    template<typename F>
    auto submit_task(F&& task) -> std::future<decltype(task())>;
};

// Factory functions for common configurations
AdvancedLayerConfig create_quality_config();
AdvancedLayerConfig create_speed_config();
AdvancedLayerConfig create_balanced_config();
AdvancedLayerConfig create_detail_config();

// Utility functions
double calculate_adaptation_efficiency(const AdaptiveLayerResult& result);
std::vector<double> merge_adjacent_layers(const std::vector<double>& heights, double tolerance);
bool validate_layer_heights(const std::vector<double>& heights, const AdvancedLayerConfig& config);

} // namespace algorithms
} // namespace turbo_snail

#endif // ADVANCED_LAYER_GENERATOR_HPP