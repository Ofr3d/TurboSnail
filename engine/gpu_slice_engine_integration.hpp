/**
 * @file gpu_slice_engine_integration.hpp
 * @brief GPU-accelerated slice engine integration for TurboSnail
 *
 * Integration layer between GPU acceleration framework and the main slicing engine.
 * Provides seamless GPU acceleration with CPU fallback capabilities.
 */

#pragma once

#include "slice_engine.hpp"
#include "gpu_slicer.hpp"
#include "gpu_mesh_processing_kernels.cl"
#include "gpu_advanced_slicing_kernels.cl"
#include "../geometry/geometry_queries.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <memory>
#include <vector>
#include <chrono>
#include <functional>

namespace turbo_snail {
namespace engine {

/**
 * @brief GPU slice engine configuration
 */
struct GPUSliceEngineConfig {
    // GPU acceleration settings
    bool enable_gpu_acceleration = true;
    bool enable_adaptive_slicing = true;
    bool enable_support_optimization = true;
    bool enable_mesh_processing_gpu = true;

    // Performance settings
    int max_gpu_memory_mb = 2048;
    int triangle_batch_size = 50000;
    int layer_batch_size = 100;
    float gpu_memory_threshold = 0.8f;  // Use GPU if < 80% memory

    // Quality settings
    double geometric_tolerance = 1e-6;
    bool enable_quality_validation = true;
    bool enable_error_correction = true;

    // Fallback settings
    bool enable_cpu_fallback = true;
    int cpu_fallback_threshold = 10000;  // Triangle count for CPU fallback
    bool enable_hybrid_processing = true;

    GPUSliceEngineConfig() = default;
};

/**
 * @brief GPU slice engine statistics
 */
struct GPUSliceEngineStats {
    // Processing statistics
    double total_processing_time = 0.0;
    double gpu_processing_time = 0.0;
    double cpu_processing_time = 0.0;
    double memory_transfer_time = 0.0;

    // Resource usage
    size_t triangles_processed = 0;
    size_t layers_generated = 0;
    size_t gpu_memory_used_mb = 0;
    size_t cpu_memory_used_mb = 0;

    // Performance metrics
    double gpu_speedup_factor = 1.0;
    double accuracy_score = 1.0;
    int processing_batches = 0;
    int fallback_operations = 0;

    // Quality metrics
    int degenerate_triangles_removed = 0;
    int vertices_merged = 0;
    int support_points_optimized = 0;

    GPUSliceEngineStats() = default;
};

/**
 * @brief GPU-accelerated slice engine integration
 */
class GPUSliceEngineIntegration {
public:
    explicit GPUSliceEngineIntegration(const GPUSliceEngineConfig& config = GPUSliceEngineConfig());
    ~GPUSliceEngineIntegration();

    // Main interface
    bool initialize();
    SliceResult slice_mesh_gpu_accelerated(
        const geometry::Mesh& mesh,
        const config::PrintConfig& print_config
    );

    // Configuration
    void set_config(const GPUSliceEngineConfig& config);
    const GPUSliceEngineConfig& get_config() const;

    // Statistics and monitoring
    const GPUSliceEngineStats& get_stats() const;
    void reset_stats();
    std::string get_performance_report() const;

    // GPU capabilities
    bool is_gpu_available() const;
    bool is_gpu_recommended(const geometry::Mesh& mesh) const;
    std::vector<std::string> get_gpu_capabilities() const;

    // Advanced features
    bool enable_adaptive_slicing(bool enable);
    bool enable_support_optimization(bool enable);
    bool enable_mesh_optimization(bool enable);

    // Memory management
    size_t estimate_memory_requirements(const geometry::Mesh& mesh, size_t layer_count) const;
    void optimize_memory_usage();
    void clear_gpu_cache();

private:
    // Core GPU processing pipeline
    SliceResult process_mesh_with_gpu(const geometry::Mesh& mesh, const config::PrintConfig& config);
    SliceResult process_mesh_with_cpu(const geometry::Mesh& mesh, const config::PrintConfig& config);
    SliceResult process_mesh_hybrid(const geometry::Mesh& mesh, const config::PrintConfig& config);

    // Mesh preprocessing
    geometry::Mesh preprocess_mesh_for_gpu(const geometry::Mesh& mesh);
    geometry::Mesh optimize_mesh_structure(const geometry::Mesh& mesh);
    bool validate_mesh_for_gpu_processing(const geometry::Mesh& mesh) const;

    // GPU memory management
    bool allocate_gpu_memory(size_t required_memory);
    void deallocate_gpu_memory();
    bool upload_mesh_to_gpu(const geometry::Mesh& mesh);
    bool download_results_from_gpu(std::vector<SliceLayer>& layers);

    // Layer generation
    std::vector<double> generate_layer_heights_gpu(const geometry::Mesh& mesh, const config::PrintConfig& config);
    std::vector<SliceLayer> generate_layers_gpu(const geometry::Mesh& mesh, const std::vector<double>& layer_heights);

    // Perimeter and infill generation
    geometry::Polygons generate_perimeters_gpu(const geometry::Polygons& contours, const SliceLayer& layer);
    geometry::Polygons generate_infill_gpu(const geometry::Polygons& boundaries, const SliceLayer& layer);

    // Support structure generation
    geometry::Polygons generate_supports_gpu(const std::vector<SliceLayer>& layers, const config::PrintConfig& config);
    bool optimize_support_structures_gpu(std::vector<geometry::Polygons>& support_layers);

    // Quality validation and error correction
    bool validate_gpu_results(const SliceResult& result) const;
    SliceResult correct_gpu_errors(const SliceResult& result, const SliceResult& cpu_reference);
    double calculate_accuracy_score(const SliceResult& gpu_result, const SliceResult& cpu_result) const;

    // Performance monitoring
    void start_timing(const std::string& operation);
    void end_timing(const std::string& operation);
    void update_performance_stats(const SliceResult& result);

    // Threading and async processing
    void setup_worker_threads();
    void process_async_queue();
    void stop_worker_threads();

    // GPU resource management
    bool initialize_gpu_resources();
    void cleanup_gpu_resources();
    bool reinitialize_if_needed();

    // Configuration and state
    GPUSliceEngineConfig config_;
    GPUSliceEngineStats stats_;
    std::unique_ptr<gpu::GPUSlicer> gpu_slicer_;

    // Worker threads for async processing
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> stop_workers_{false};
    std::mutex gpu_mutex_;
    std::mutex stats_mutex_;

    // GPU memory tracking
    size_t allocated_gpu_memory_ = 0;
    size_t peak_gpu_memory_ = 0;
    bool gpu_memory_warning_issued_ = false;

    // Performance timing
    std::unordered_map<std::string, std::chrono::high_resolution_clock::time_point> operation_timers_;

    // Cache and optimization
    struct MeshCache {
        geometry::Mesh cached_mesh;
        std::vector<SliceLayer> cached_layers;
        config::PrintConfig cached_config;
        bool is_valid = false;
        std::chrono::steady_clock::time_point cache_time;
    };

    MeshCache mesh_cache_;
    std::mutex cache_mutex_;

    // Fallback CPU engine
    std::unique_ptr<SliceEngine> cpu_fallback_engine_;

    // Utility functions
    bool check_gpu_capabilities() const;
    size_t estimate_vram_usage(const geometry::Mesh& mesh, size_t layer_count) const;
    void log_gpu_operation(const std::string& operation, double duration_ms) const;
    void update_memory_stats();
    void handle_gpu_error(const std::string& operation, const std::exception& e);

    // Quality assessment
    double assess_mesh_quality(const geometry::Mesh& mesh) const;
    bool should_use_gpu_for_mesh(const geometry::Mesh& mesh) const;
    bool should_use_cpu_fallback(const geometry::Mesh& mesh) const;

    // Integration with existing algorithms
    std::unique_ptr<algorithms::ProfessionalPerimeterGenerator> perimeter_generator_;
    std::unique_ptr<algorithms::AdvancedInfillGenerator> infill_generator_;
    std::unique_ptr<toolpath::SupportGenerator> support_generator_;
};

/**
 * @brief Factory functions for common GPU configurations
 */
GPUSliceEngineConfig create_performance_gpu_config();
GPUSliceEngineConfig create_quality_gpu_config();
GPUSliceEngineConfig create_balanced_gpu_config();
GPUSliceEngineConfig create_memory_optimized_gpu_config();

/**
 * @brief GPU acceleration utility functions
 */
bool is_gpu_acceleration_supported();
size_t get_recommended_batch_size(const geometry::Mesh& mesh);
double estimate_gpu_speedup(const geometry::Mesh& mesh, size_t layer_count);
std::string get_gpu_acceleration_status();

/**
 * @brief GPU mesh processing utilities
 */
namespace gpu_mesh_utils {

geometry::Mesh optimize_mesh_for_gpu(const geometry::Mesh& mesh, const GPUSliceEngineConfig& config);
bool validate_gpu_mesh_compatibility(const geometry::Mesh& mesh);
std::vector<std::string> analyze_mesh_optimization_opportunities(const geometry::Mesh& mesh);
double calculate_gpu_processing_efficiency(const geometry::Mesh& mesh);

} // namespace gpu_mesh_utils

/**
 * @brief GPU performance monitoring
 */
namespace gpu_monitoring {

void start_gpu_profiling();
void end_gpu_profiling();
std::string get_gpu_performance_summary();
std::vector<std::pair<std::string, double>> get_gpu_operation_times();
void reset_gpu_performance_counters();

} // namespace gpu_monitoring

} // namespace engine
} // namespace turbo_snail