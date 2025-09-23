/**
 * @file parallel_layer_generator.cpp
 * @brief Multi-threaded layer generation system for TurboSnail
 */

#include "parallel_layer_generator.hpp"
#include "../threading/parallel_processing.hpp"
#include "../mesh/mesh_processor.hpp"
#include "../../config/gcode/print_config.hpp"
#include "../../utils/performance_timer.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <future>
#include <memory>
#include <iostream>

namespace turbo_snail {
namespace algorithms {

ParallelLayerGenerator::ParallelLayerGenerator(const ParallelLayerConfig& config)
    : config_(config) {

    // Initialize thread pool
    thread_pool_ = std::make_unique<threading::ThreadPool>(config_.max_threads);

    // Validate configuration
    if (config_.layers_per_batch == 0) {
        config_.layers_per_batch = 10;
    }

    if (config_.max_threads == 0) {
        config_.max_threads = std::thread::hardware_concurrency();
    }

    // Use std::cout for logging until LOG_INFO is properly defined
    std::cout << "ParallelLayerGenerator initialized with " << config_.max_threads
              << " threads, " << config_.layers_per_batch << " layers per batch" << std::endl;
}

ParallelLayerGenerator::~ParallelLayerGenerator() {
    // Thread pool will be automatically destroyed
}

ParallelLayerResult ParallelLayerGenerator::generate_layers_parallel(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights
) {
    utils::PerformanceTimer timer;
    timer.start();

    ParallelLayerResult result;

    try {
        // Validate input
        validate_input(mesh, layer_heights);

        // Calculate optimal batch size
        size_t optimal_batch_size = calculate_optimal_batch_size(
            layer_heights.size(),
            config_.max_threads
        );

        LOG_INFO("Generating {} layers in parallel with batch size {}",
                 layer_heights.size(), optimal_batch_size);

        // Dispatch layer batches
        auto batch_futures = dispatch_layer_batches(mesh, layer_heights);

        // Collect results
        result.layers = collect_batch_results(batch_futures);

        // Calculate performance metrics
        result.generation_time_ms = timer.elapsed_milliseconds();
        result.threads_used = std::min(config_.max_threads,
                                      static_cast<size_t>(std::thread::hardware_concurrency()));

        // Estimate sequential time for efficiency calculation
        double estimated_sequential_time = estimate_sequential_time(mesh, layer_heights);
        result.parallel_efficiency = estimate_parallel_efficiency(
            layer_heights.size(),
            result.threads_used,
            result.generation_time_ms,
            estimated_sequential_time
        );

        LOG_INFO("Parallel generation completed in {:.2f}ms (efficiency: {:.1f}%)",
                 result.generation_time_ms, result.parallel_efficiency * 100.0);

    } catch (const std::exception& e) {
        LOG_ERROR("Parallel layer generation failed: {}", e.what());
        throw;
    }

    return result;
}

std::future<ParallelLayerResult> ParallelLayerGenerator::generate_layers_async(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights
) {
    return std::async(std::launch::async, [this, &mesh, &layer_heights]() {
        return generate_layers_parallel(mesh, layer_heights);
    });
}

void ParallelLayerGenerator::set_config(const ParallelLayerConfig& config) {
    config_ = config;

    // Reinitialize thread pool if thread count changed
    if (thread_pool_ && config_.max_threads != thread_pool_->get_thread_count()) {
        thread_pool_ = std::make_unique<threading::ThreadPool>(config_.max_threads);
    }
}

const ParallelLayerConfig& ParallelLayerGenerator::get_config() const {
    return config_;
}

void ParallelLayerGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void ParallelLayerGenerator::print_generation_report(const ParallelLayerResult& result) const {
    LOG_INFO("=== Parallel Layer Generation Report ===");
    LOG_INFO("Total layers generated: {}", result.layers.size());
    LOG_INFO("Generation time: {:.2f}ms", result.generation_time_ms);
    LOG_INFO("Threads used: {}", result.threads_used);
    LOG_INFO("Parallel efficiency: {:.1f}%", result.parallel_efficiency * 100.0);
    LOG_INFO("Average time per layer: {:.3f}ms",
             result.generation_time_ms / result.layers.size());

    if (stats_.batches_processed > 0) {
        LOG_INFO("Batches processed: {}", stats_.batches_processed);
        LOG_INFO("Average batch time: {:.2f}ms",
                 stats_.batch_dispatch_time / stats_.batches_processed);
    }
}

std::string ParallelLayerGenerator::get_performance_stats() const {
    std::stringstream ss;
    ss << "ParallelLayerGenerator Performance Stats:\n";
    ss << "  Layers generated: " << stats_.layers_generated << "\n";
    ss << "  Batches processed: " << stats_.batches_processed << "\n";
    ss << "  Total threads used: " << stats_.total_threads_used << "\n";
    ss << "  Total generation time: " << stats_.total_generation_time << "ms\n";
    ss << "  Batch dispatch time: " << stats_.batch_dispatch_time << "ms\n";
    ss << "  Result collection time: " << stats_.result_collection_time << "ms";
    return ss.str();
}

// Private implementation methods

std::vector<geometry::Layer> ParallelLayerGenerator::generate_layer_batch(
    const geometry::Mesh& mesh,
    const std::vector<double>& batch_heights,
    size_t start_index,
    size_t batch_size
) {
    utils::PerformanceTimer batch_timer;
    batch_timer.start();

    std::vector<geometry::Layer> batch_layers;
    batch_layers.reserve(batch_heights.size());

    try {
        for (size_t i = 0; i < batch_heights.size(); ++i) {
            double z_height = batch_heights[i];

            // Generate single layer
            auto layer = slice_single_layer(mesh, z_height);

            // Add layer metadata
            layer.layer_index = start_index + i;
            layer.z_height = z_height;
            layer.thickness = i > 0 ? z_height - batch_heights[i-1] : 0.2; // Default thickness

            batch_layers.push_back(layer);

            // Update progress
            if (progress_callback_) {
                double progress = static_cast<double>(start_index + i + 1) /
                                 static_cast<double>(stats_.layers_generated);
                progress_callback_(progress);
            }
        }

        double batch_time = batch_timer.elapsed_milliseconds();
        LOG_DEBUG("Batch {}-{} completed in {:.2f}ms",
                  start_index, start_index + batch_size - 1, batch_time);

    } catch (const std::exception& e) {
        LOG_ERROR("Batch generation failed for layers {}-{}: {}",
                  start_index, start_index + batch_size - 1, e.what());
        throw;
    }

    return batch_layers;
}

std::vector<geometry::Layer> ParallelLayerGenerator::slice_single_layer(
    const geometry::Mesh& mesh,
    double z_height
) {
    // Use the existing mesh processor for slicing
    mesh_processor::MeshProcessor processor;

    // Create a simple slice at the given z-height
    auto contours = processor.slice_mesh_at_height(mesh, z_height);

    geometry::Layer layer;
    layer.contours = contours;
    layer.z_height = z_height;

    // Add basic layer properties
    layer.has_support = false;
    layer.is_solid_layer = false;

    return std::vector<geometry::Layer>{layer};
}

std::vector<std::future<std::vector<geometry::Layer>>> ParallelLayerGenerator::dispatch_layer_batches(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights
) {
    utils::PerformanceTimer dispatch_timer;
    dispatch_timer.start();

    std::vector<std::future<std::vector<geometry::Layer>>> batch_futures;

    size_t total_layers = layer_heights.size();
    size_t batch_size = calculate_optimal_batch_size(total_layers, config_.max_threads);

    LOG_DEBUG("Dispatching {} layers in batches of {}", total_layers, batch_size);

    for (size_t start_idx = 0; start_idx < total_layers; start_idx += batch_size) {
        size_t end_idx = std::min(start_idx + batch_size, total_layers);
        size_t current_batch_size = end_idx - start_idx;

        // Extract layer heights for this batch
        std::vector<double> batch_heights(
            layer_heights.begin() + start_idx,
            layer_heights.begin() + end_idx
        );

        // Submit batch to thread pool
        auto future = thread_pool_->submit([this, &mesh, batch_heights, start_idx, current_batch_size]() {
            return generate_layer_batch(mesh, batch_heights, start_idx, current_batch_size);
        });

        batch_futures.push_back(std::move(future));
    }

    stats_.batch_dispatch_time += dispatch_timer.elapsed_milliseconds();
    LOG_DEBUG("Dispatched {} batches in {:.2f}ms", batch_futures.size(), stats_.batch_dispatch_time);

    return batch_futures;
}

std::vector<geometry::Layer> ParallelLayerGenerator::collect_batch_results(
    std::vector<std::future<std::vector<geometry::Layer>>>& batch_futures
) {
    utils::PerformanceTimer collection_timer;
    collection_timer.start();

    std::vector<geometry::Layer> all_layers;

    try {
        // Wait for all batches to complete and collect results
        for (auto& future : batch_futures) {
            auto batch_layers = future.get();
            all_layers.insert(all_layers.end(),
                             batch_layers.begin(), batch_layers.end());
        }

        // Sort layers by z-height to ensure proper ordering
        std::sort(all_layers.begin(), all_layers.end(),
                  [](const geometry::Layer& a, const geometry::Layer& b) {
                      return a.z_height < b.z_height;
                  });

        stats_.result_collection_time += collection_timer.elapsed_milliseconds();
        LOG_DEBUG("Collected {} layers in {:.2f}ms", all_layers.size(), stats_.result_collection_time);

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to collect batch results: {}", e.what());
        throw;
    }

    return all_layers;
}

std::vector<double> ParallelLayerGenerator::optimize_layer_heights(
    const geometry::Mesh& mesh,
    const std::vector<double>& input_heights
) {
    // Basic optimization: ensure layer heights are strictly increasing
    std::vector<double> optimized = input_heights;

    std::sort(optimized.begin(), optimized.end());

    // Remove duplicates that are too close
    auto last = std::unique(optimized.begin(), optimized.end(),
                           [](double a, double b) {
                               return std::abs(b - a) < 0.001; // 1mm minimum difference
                           });
    optimized.erase(last, optimized.end());

    return optimized;
}

size_t ParallelLayerGenerator::calculate_optimal_batch_size(
    size_t total_layers,
    size_t available_threads
) const {
    if (total_layers == 0) return 0;

    // Use configured batch size if reasonable
    if (config_.layers_per_batch > 0 &&
        config_.layers_per_batch <= total_layers &&
        config_.layers_per_batch <= total_layers / available_threads * 2) {
        return config_.layers_per_batch;
    }

    // Calculate optimal batch size based on thread count
    size_t batches_per_thread = std::max(size_t(1), total_layers / (available_threads * 2));
    return std::max(size_t(1), std::min(total_layers, batches_per_thread));
}

void ParallelLayerGenerator::update_progress(double progress, size_t completed, size_t total) {
    if (progress_callback_) {
        progress_callback_(progress);
    }

    // Update internal statistics
    stats_.layers_generated = completed;
}

void ParallelLayerGenerator::validate_input(const geometry::Mesh& mesh, const std::vector<double>& layer_heights) const {
    if (mesh.vertices.empty()) {
        throw std::invalid_argument("Mesh has no vertices");
    }

    if (mesh.faces.empty()) {
        throw std::invalid_argument("Mesh has no faces");
    }

    if (layer_heights.empty()) {
        throw std::invalid_argument("No layer heights specified");
    }

    // Check if layer heights are within mesh bounds
    auto bounds = mesh.calculate_bounds();
    for (double height : layer_heights) {
        if (height < bounds.min.z || height > bounds.max.z) {
            LOG_WARN("Layer height {:.2f} is outside mesh bounds [{:.2f}, {:.2f}]",
                     height, bounds.min.z, bounds.max.z);
        }
    }
}

double ParallelLayerGenerator::estimate_sequential_time(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights
) const {
    // Simple estimation based on mesh complexity and layer count
    double base_time_per_layer = 0.5; // Base time in ms
    double complexity_factor = mesh.faces.size() / 1000.0; // Complexity based on face count

    return layer_heights.size() * base_time_per_layer * (1.0 + complexity_factor);
}

// Factory functions for common configurations

ParallelLayerConfig create_performance_config() {
    ParallelLayerConfig config;
    config.max_threads = std::thread::hardware_concurrency();
    config.layers_per_batch = 5;  // Smaller batches for better load balancing
    config.enable_gpu_acceleration = true;
    config.enable_work_stealing = true;
    config.progress_callback_interval = 0.05;
    return config;
}

ParallelLayerConfig create_quality_config() {
    ParallelLayerConfig config;
    config.max_threads = std::max(2u, std::thread::hardware_concurrency() / 2);
    config.layers_per_batch = 3;  // Even smaller batches for quality
    config.enable_gpu_acceleration = false;  // Prefer CPU for quality
    config.enable_work_stealing = false;
    config.progress_callback_interval = 0.02;
    return config;
}

ParallelLayerConfig create_balanced_config() {
    ParallelLayerConfig config;
    config.max_threads = std::max(2u, std::thread::hardware_concurrency() - 1);
    config.layers_per_batch = 8;  // Moderate batch size
    config.enable_gpu_acceleration = true;
    config.enable_work_stealing = true;
    config.progress_callback_interval = 0.1;
    return config;
}

// Utility functions

double estimate_parallel_efficiency(
    size_t layers_generated,
    size_t threads_used,
    double parallel_time,
    double estimated_sequential_time
) {
    if (threads_used <= 1 || parallel_time <= 0.0) {
        return 1.0;
    }

    double ideal_parallel_time = estimated_sequential_time / threads_used;
    double efficiency = ideal_parallel_time / parallel_time;

    return std::min(1.0, std::max(0.0, efficiency));
}

size_t calculate_optimal_thread_count(
    size_t layer_count,
    size_t available_cores,
    double memory_constraint_factor
) {
    if (layer_count < 10) {
        return 1;  // Not enough work for multiple threads
    }

    if (available_cores <= 2) {
        return available_cores;
    }

    // Reduce thread count for memory constraints
    size_t memory_limited_threads = static_cast<size_t>(available_cores * memory_constraint_factor);

    // Use fewer threads for small layer counts
    size_t layer_based_threads = std::min(layer_count / 5, available_cores);

    return std::max(1u, std::min(memory_limited_threads, layer_based_threads));
}

} // namespace algorithms
} // namespace turbo_snail