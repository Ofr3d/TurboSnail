/**
 * @file parallel_layer_generator.hpp
 * @brief Multi-threaded layer generation system for TurboSnail
 *
 * This module implements high-performance parallel layer generation using
 * the existing threading infrastructure and slicing algorithms.
 */

#ifndef PARALLEL_LAYER_GENERATOR_HPP
#define PARALLEL_LAYER_GENERATOR_HPP

#include "../geometry/geometry_types.hpp"
#include "../../config/gcode/print_config.hpp"
#include "../../utils/performance_timer.hpp"
#include "../../utils/logging.hpp"
#include "../threading/parallel_processing.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <future>

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Configuration for parallel layer generation
 */
struct ParallelLayerConfig {
    size_t max_threads = std::thread::hardware_concurrency();
    size_t layers_per_batch = 10;
    bool enable_gpu_acceleration = false;
    bool enable_work_stealing = true;
    double progress_callback_interval = 0.1;

    ParallelLayerConfig() = default;
};

/**
 * @brief Layer generation result with timing information
 */
struct ParallelLayerResult {
    geometry::Layers layers;
    double generation_time_ms = 0.0;
    size_t threads_used = 0;
    double parallel_efficiency = 0.0;

    ParallelLayerResult() = default;
};

/**
 * @brief High-performance parallel layer generator
 *
 * This class implements multi-threaded layer generation using:
 * - Thread pool for parallel processing
 * - Batch processing for efficiency
 * - Work stealing for load balancing
 * - GPU acceleration when available
 */
class ParallelLayerGenerator {
public:
    explicit ParallelLayerGenerator(const ParallelLayerConfig& config = ParallelLayerConfig());
    ~ParallelLayerGenerator();

    // Main generation methods
    ParallelLayerResult generate_layers_parallel(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    std::future<ParallelLayerResult> generate_layers_async(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    // Configuration methods
    void set_config(const ParallelLayerConfig& config);
    const ParallelLayerConfig& get_config() const;
    void set_progress_callback(std::function<void(double)> callback);

    // Performance monitoring
    void print_generation_report(const ParallelLayerResult& result) const;
    std::string get_performance_stats() const;

private:
    // Core parallel algorithms
    std::vector<geometry::Layer> generate_layer_batch(
        const geometry::Mesh& mesh,
        const std::vector<double>& batch_heights,
        size_t start_index,
        size_t batch_size
    );

    std::vector<geometry::Layer> slice_single_layer(
        const geometry::Mesh& mesh,
        double z_height
    );

    // Threading and batch management
    std::vector<std::future<std::vector<geometry::Layer>>> dispatch_layer_batches(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    std::vector<geometry::Layer> collect_batch_results(
        std::vector<std::future<std::vector<geometry::Layer>>>& batch_futures
    );

    // Optimization methods
    std::vector<double> optimize_layer_heights(
        const geometry::Mesh& mesh,
        const std::vector<double>& input_heights
    );

    size_t calculate_optimal_batch_size(
        size_t total_layers,
        size_t available_threads
    ) const;

    // Utility methods
    void update_progress(double progress, size_t completed, size_t total);
    void validate_input(const geometry::Mesh& mesh, const std::vector<double>& layer_heights) const;

    // Member variables
    ParallelLayerConfig config_;
    std::unique_ptr<threading::ThreadPool> thread_pool_;
    std::function<void(double)> progress_callback_;

    // Performance tracking
    mutable struct {
        size_t layers_generated = 0;
        size_t batches_processed = 0;
        size_t total_threads_used = 0;
        double total_generation_time = 0.0;
        double batch_dispatch_time = 0.0;
        double result_collection_time = 0.0;
    } stats_;
};

// Factory functions for common configurations
ParallelLayerConfig create_performance_config();
ParallelLayerConfig create_quality_config();
ParallelLayerConfig create_balanced_config();

// Utility functions
double estimate_parallel_efficiency(
    size_t layers_generated,
    size_t threads_used,
    double parallel_time,
    double estimated_sequential_time
);

size_t calculate_optimal_thread_count(
    size_t layer_count,
    size_t available_cores,
    double memory_constraint_factor = 1.0
);

} // namespace algorithms
} // namespace turbo_snail

#endif // PARALLEL_LAYER_GENERATOR_HPP