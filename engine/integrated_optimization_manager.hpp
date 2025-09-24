/**
 * @file integrated_optimization_manager.hpp
 * @brief Master optimization coordinator that integrates all performance systems
 *
 * This module coordinates GPU acceleration, multi-threading, memory management,
 * and algorithmic optimizations to provide maximum performance for TurboSnail.
 */

#pragma once

#include "../gpu/gpu_acceleration.hpp"
#include "../threading/parallel_processing.hpp"
#include "industrial_optimization_manager.hpp"
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>

namespace turbo_snail {
namespace optimization {

/**
 * @brief Optimization modes for different use cases
 */
enum class OptimizationMode {
    BALANCED,         // Balanced performance and quality
    PERFORMANCE,      // Maximum performance
    QUALITY,          // Maximum quality
    MEMORY_EFFICIENT, // Memory efficiency priority
    BATTERY_SAVER,    // Power efficiency priority
    CUSTOM            // User-defined configuration
};

/**
 * @brief System resource allocation
 */
struct ResourceAllocation {
    size_t cpu_threads;
    size_t gpu_memory_mb;
    size_t system_memory_mb;
    float gpu_utilization_percent;
    float cpu_utilization_percent;

    ResourceAllocation() : cpu_threads(0), gpu_memory_mb(0), system_memory_mb(0),
                          gpu_utilization_percent(0.0f), cpu_utilization_percent(0.0f) {}
};

/**
 * @brief Comprehensive optimization configuration
 */
struct OptimizationConfig {
    OptimizationMode mode;
    ResourceAllocation resources;
    bool enable_gpu_acceleration;
    bool enable_multi_threading;
    bool enable_memory_pooling;
    bool enable_async_processing;
    bool enable_adaptive_quality;
    bool enable_predictive_optimization;
    size_t max_concurrent_tasks;
    std::chrono::milliseconds optimization_timeout;

    OptimizationConfig() : mode(OptimizationMode::BALANCED),
                          enable_gpu_acceleration(true), enable_multi_threading(true),
                          enable_memory_pooling(true), enable_async_processing(true),
                          enable_adaptive_quality(true), enable_predictive_optimization(true),
                          max_concurrent_tasks(8), optimization_timeout(std::chrono::milliseconds(30000)) {}
};

/**
 * @brief Performance metrics and KPIs
 */
struct PerformanceMetrics {
    // Timing metrics
    std::chrono::microseconds total_processing_time;
    std::chrono::microseconds gpu_processing_time;
    std::chrono::microseconds cpu_processing_time;
    std::chrono::microseconds io_time;
    std::chrono::microseconds overhead_time;

    // Resource utilization
    float cpu_utilization_percent;
    float gpu_utilization_percent;
    float memory_utilization_percent;
    float disk_utilization_percent;

    // Performance indicators
    double operations_per_second;
    double megapixels_processed_per_second;
    double layers_processed_per_second;
    double triangles_processed_per_second;

    // Quality metrics
    float mesh_quality_score;
    float slicing_accuracy;
    float gcode_efficiency;
    float print_time_accuracy;

    // Memory metrics
    size_t peak_memory_usage_mb;
    size_t current_memory_usage_mb;
    size_t gpu_memory_usage_mb;
    size_t system_memory_usage_mb;

    // Efficiency metrics
    float speedup_factor;
    float efficiency_score;
    float resource_utilization_score;
    float overall_performance_score;

    PerformanceMetrics() : total_processing_time(0), gpu_processing_time(0),
                           cpu_processing_time(0), io_time(0), overhead_time(0),
                           cpu_utilization_percent(0.0f), gpu_utilization_percent(0.0f),
                           memory_utilization_percent(0.0f), disk_utilization_percent(0.0f),
                           operations_per_second(0.0), megapixels_processed_per_second(0.0),
                           layers_processed_per_second(0.0), triangles_processed_per_second(0.0),
                           mesh_quality_score(0.0f), slicing_accuracy(0.0f),
                           gcode_efficiency(0.0f), print_time_accuracy(0.0f),
                           peak_memory_usage_mb(0), current_memory_usage_mb(0),
                           gpu_memory_usage_mb(0), system_memory_usage_mb(0),
                           speedup_factor(1.0f), efficiency_score(0.0f),
                           resource_utilization_score(0.0f), overall_performance_score(0.0f) {}
};

/**
 * @brief Optimization pipeline stages
 */
enum class OptimizationStage {
    PREPROCESSING,     // Mesh loading and validation
    MESH_OPTIMIZATION, // Mesh repair and optimization
    SLICING,          // Model slicing operations
    PATH_GENERATION,  // Toolpath generation
    GCODE_GENERATION, // G-code creation and optimization
    POSTPROCESSING    // Final optimization and output
};

/**
 * @brief Master optimization manager that coordinates all systems
 */
class IntegratedOptimizationManager {
public:
    IntegratedOptimizationManager();
    ~IntegratedOptimizationManager();

    // Initialization and configuration
    bool initialize(const OptimizationConfig& config = OptimizationConfig());
    void shutdown();

    // Configuration management
    void set_optimization_mode(OptimizationMode mode);
    void configure_resources(const ResourceAllocation& allocation);
    void enable_optimization_system(const std::string& system_name, bool enable);
    void set_custom_optimization_parameters(const std::unordered_map<std::string, float>& parameters);

    // Main optimization pipeline
    template<typename MeshType>
    std::future<MeshType> optimize_mesh_async(MeshType mesh);

    template<typename MeshType, typename SliceParams>
    std::future<typename SliceParams::SliceResult> slice_mesh_async(
        const MeshType& mesh, const SliceParams& params);

    template<typename SliceResult>
    std::future<std::string> generate_gcode_async(const SliceResult& slice_result);

    // Stage-specific optimization
    template<typename MeshType>
    MeshType optimize_mesh_stage(MeshType mesh, OptimizationStage stage);

    template<typename SliceResult>
    SliceResult optimize_slice_result(SliceResult result, OptimizationStage stage);

    template<typename GCodeType>
    GCodeType optimize_gcode(GCodeType gcode, OptimizationStage stage);

    // Performance monitoring
    const PerformanceMetrics& get_performance_metrics() const { return metrics_; }
    void reset_performance_metrics();
    std::string generate_performance_report() const;
    std::vector<std::string> get_optimization_recommendations() const;

    // Resource management
    ResourceAllocation get_optimal_resource_allocation() const;
    void rebalance_resources();
    void set_resource_limits(const ResourceAllocation& limits);

    // Adaptive optimization
    void enable_adaptive_optimization(bool enable);
    void set_performance_target(float target_score);
    void enable_predictive_optimization(bool enable);

    // Advanced features
    void enable_machine_learning_optimization(bool enable);
    void enable_real_time_optimization(bool enable);
    void enable_distributed_processing(bool enable);

private:
    // Optimization systems
    std::unique_ptr<gpu::GPUAccelerationManager> gpu_manager_;
    std::unique_ptr<threading::ThreadPool> thread_pool_;
    std::unique_ptr<threading::ParallelMeshProcessor> mesh_processor_;
    std::unique_ptr<threading::ParallelSlicingEngine> slicing_engine_;
    std::unique_ptr<threading::ParallelGCodeGenerator> gcode_generator_;
    std::unique_ptr<IndustrialOptimizationManager> industrial_optimizer_;

    // Configuration
    OptimizationConfig config_;
    ResourceAllocation resource_limits_;
    std::unordered_map<std::string, bool> enabled_systems_;

    // Performance monitoring
    mutable std::mutex metrics_mutex_;
    PerformanceMetrics metrics_;
    std::vector<PerformanceMetrics> historical_metrics_;

    // Adaptive optimization
    bool adaptive_optimization_enabled_;
    float performance_target_;
    bool predictive_optimization_enabled_;
    bool ml_optimization_enabled_;
    bool real_time_optimization_enabled_;
    bool distributed_processing_enabled_;

    // Resource management
    mutable std::mutex resource_mutex_;
    ResourceAllocation current_allocation_;
    threading::LoadBalancer* load_balancer_;

    // Optimization pipeline
    std::vector<std::function<void()>> optimization_pipeline_;
    std::unordered_map<OptimizationStage, std::vector<std::function<void()>>> stage_optimizers_;

    // Initialization
    bool initialize_gpu_system();
    bool initialize_threading_system();
    bool initialize_optimization_pipeline();
    bool initialize_adaptive_systems();

    // Configuration management
    void apply_optimization_mode();
    void allocate_system_resources();
    void configure_optimization_pipeline();
    void setup_adaptive_optimization();

    // Resource management
    void optimize_resource_allocation();
    void monitor_resource_usage();
    void handle_resource_constraints();
    void implement_fallback_strategies();

    // Performance monitoring
    void update_performance_metrics();
    void analyze_performance_trends();
    void generate_optimization_insights();
    void update_historical_metrics();

    // Adaptive optimization
    void adapt_to_workload();
    void predict_resource_requirements();
    void optimize_in_real_time();
    void learn_from_patterns();

    // Pipeline execution
    template<typename InputType, typename OutputType>
    OutputType execute_optimization_pipeline(
        InputType input,
        OptimizationStage start_stage,
        OptimizationStage end_stage);

    // Stage-specific optimizations
    void setup_mesh_optimization_pipeline();
    void setup_slicing_optimization_pipeline();
    void setup_gcode_optimization_pipeline();

    // Utility functions
    bool is_system_available(const std::string& system_name) const;
    float calculate_performance_score() const;
    ResourceAllocation estimate_resource_requirements(const std::string& operation) const;
    void log_optimization_event(const std::string& event, const std::string& details);
};

/**
 * @brief Specialized mesh optimization pipeline
 */
template<typename MeshType>
class MeshOptimizationPipeline {
public:
    MeshOptimizationPipeline(IntegratedOptimizationManager& manager);
    ~MeshOptimizationPipeline();

    std::future<MeshType> optimize_mesh_async(MeshType mesh);
    MeshType optimize_mesh(MeshType mesh);

    // Stage-specific optimization
    std::future<MeshType> preprocess_mesh_async(MeshType mesh);
    std::future<MeshType> validate_mesh_async(MeshType mesh);
    std::future<MeshType> repair_mesh_async(MeshType mesh);
    std::future<MeshType> optimize_topology_async(MeshType mesh);
    std::future<MeshType> finalize_mesh_async(MeshType mesh);

private:
    IntegratedOptimizationManager& manager_;

    // Optimization parameters
    bool enable_gpu_acceleration_;
    bool enable_parallel_processing_;
    bool enable_adaptive_quality_;
    float quality_threshold_;

    // Pipeline stages
    std::vector<std::function<MeshType(MeshType)>> pipeline_stages_;

    // Stage implementations
    MeshType preprocess_mesh(MeshType mesh);
    MeshType validate_mesh(MeshType mesh);
    MeshType repair_mesh(MeshType mesh);
    MeshType optimize_topology(MeshType mesh);
    MeshType finalize_mesh(MeshType mesh);

    // Performance optimization
    template<typename StageFunc>
    MeshType execute_stage_with_optimization(MeshType mesh, StageFunc stage_func, const std::string& stage_name);
};

/**
 * @brief Specialized slicing optimization pipeline
 */
template<typename MeshType, typename SliceParams>
class SlicingOptimizationPipeline {
public:
    SlicingOptimizationPipeline(IntegratedOptimizationManager& manager);
    ~SlicingOptimizationPipeline();

    using SliceResult = typename SliceParams::SliceResult;

    std::future<SliceResult> slice_mesh_async(const MeshType& mesh, const SliceParams& params);
    SliceResult slice_mesh(const MeshType& mesh, const SliceParams& params);

    // Stage-specific optimization
    std::future<std::vector<float>> calculate_optimal_layers_async(const MeshType& mesh, const SliceParams& params);
    std::future<SliceResult> generate_layers_async(const MeshType& mesh, const std::vector<float>& layer_heights);
    std::future<SliceResult> optimize_toolpaths_async(SliceResult slice_result);
    std::future<SliceResult> finalize_slice_result_async(SliceResult slice_result);

private:
    IntegratedOptimizationManager& manager_;

    // Optimization parameters
    bool enable_adaptive_layers_;
    bool enable_parallel_slicing_;
    bool enable_gpu_offloading_;
    float efficiency_threshold_;

    // Pipeline stages
    std::vector<std::function<SliceResult(SliceResult)>> pipeline_stages_;

    // Stage implementations
    std::vector<float> calculate_optimal_layers(const MeshType& mesh, const SliceParams& params);
    SliceResult generate_layers(const MeshType& mesh, const std::vector<float>& layer_heights);
    SliceResult optimize_toolpaths(SliceResult slice_result);
    SliceResult finalize_slice_result(SliceResult slice_result);

    // Performance optimization
    template<typename StageFunc>
    SliceResult execute_stage_with_optimization(SliceResult slice_result, StageFunc stage_func, const std::string& stage_name);
};

/**
 * @brief Real-time optimization system for interactive use
 */
class RealTimeOptimizer {
public:
    RealTimeOptimizer(IntegratedOptimizationManager& manager);
    ~RealTimeOptimizer();

    // Real-time optimization
    void optimize_for_interactivity();
    void optimize_for_batch_processing();
    void optimize_for_quality();
    void optimize_for_speed();

    // Dynamic adjustment
    void adjust_to_system_load();
    void respond_to_user_interaction();
    void prioritize_critical_operations();

    // Monitoring
    float get_responsiveness_score() const;
    float get_interactivity_score() const;
    std::string get_optimization_status() const;

private:
    IntegratedOptimizationManager& manager_;

    // Real-time parameters
    bool interactivity_mode_;
    float responsiveness_target_;
    float interactivity_weight_;

    // Dynamic adjustment
    void monitor_system_performance();
    void optimize_for_low_latency();
    void balance_quality_and_speed();
    void implement_adaptive_timeouts();

    // Performance tracking
    mutable std::mutex stats_mutex_;
    float current_responsiveness_;
    float current_interactivity_;
    std::chrono::steady_clock::time_point last_optimization_;
};

/**
 * @brief Global optimization manager instance
 */
extern IntegratedOptimizationManager g_integrated_optimizer;

/**
 * @brief Initialization and convenience functions
 */
bool initialize_optimization_system(const OptimizationConfig& config = OptimizationConfig());
void shutdown_optimization_system();

// Convenience functions for common operations
template<typename MeshType>
std::future<MeshType> optimize_mesh_async(MeshType mesh) {
    return g_integrated_optimizer.optimize_mesh_async(std::move(mesh));
}

template<typename MeshType, typename SliceParams>
std::future<typename SliceParams::SliceResult> slice_mesh_async(
    const MeshType& mesh, const SliceParams& params) {
    return g_integrated_optimizer.slice_mesh_async(mesh, params);
}

template<typename SliceResult>
std::future<std::string> generate_gcode_async(const SliceResult& slice_result) {
    return g_integrated_optimizer.generate_gcode_async(slice_result);
}

// Template implementations
template<typename MeshType>
std::future<MeshType> IntegratedOptimizationManager::optimize_mesh_async(MeshType mesh) {
    return execute_optimization_pipeline<MeshType, MeshType>(
        std::move(mesh),
        OptimizationStage::PREPROCESSING,
        OptimizationStage::MESH_OPTIMIZATION
    );
}

template<typename MeshType, typename SliceParams>
std::future<typename SliceParams::SliceResult> IntegratedOptimizationManager::slice_mesh_async(
    const MeshType& mesh, const SliceParams& params) {

    auto mesh_future = optimize_mesh_async(mesh);

    return std::async(std::launch::async, [this, params, mesh_future]() -> typename SliceParams::SliceResult {
        auto optimized_mesh = mesh_future.get();

        return execute_optimization_pipeline<MeshType, typename SliceParams::SliceResult>(
            optimized_mesh,
            OptimizationStage::SLICING,
            OptimizationStage::PATH_GENERATION
        );
    });
}

template<typename SliceResult>
std::future<std::string> IntegratedOptimizationManager::generate_gcode_async(const SliceResult& slice_result) {
    return execute_optimization_pipeline<SliceResult, std::string>(
        slice_result,
        OptimizationStage::GCODE_GENERATION,
        OptimizationStage::POSTPROCESSING
    );
}

template<typename InputType, typename OutputType>
OutputType IntegratedOptimizationManager::execute_optimization_pipeline(
    InputType input,
    OptimizationStage start_stage,
    OptimizationStage end_stage) {

    auto start_time = std::chrono::steady_clock::now();

    // Apply pipeline stages
    OutputType result = input; // This would need proper type conversion

    for (auto stage = static_cast<int>(start_stage); stage <= static_cast<int>(end_stage); ++stage) {
        auto stage_start = std::chrono::steady_clock::now();

        // Apply stage-specific optimizations
        if (stage_optimizers_.find(static_cast<OptimizationStage>(stage)) != stage_optimizers_.end()) {
            for (auto& optimizer : stage_optimizers_[static_cast<OptimizationStage>(stage)]) {
                optimizer(); // This would need proper parameter passing
            }
        }

        auto stage_end = std::chrono::steady_clock::now();
        auto stage_duration = std::chrono::duration_cast<std::chrono::microseconds>(stage_end - stage_start);

        // Update metrics
        std::lock_guard<std::mutex> lock(metrics_mutex_);
        metrics_.total_processing_time += stage_duration;
    }

    auto end_time = std::chrono::steady_clock::now();
    metrics_.total_processing_time = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

    return result;
}

} // namespace optimization
} // namespace turbo_snail