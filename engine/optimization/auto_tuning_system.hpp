/**
 * @file auto_tuning_system.hpp
 * @brief Auto-Tuning System for TurboSnail Critical Path Optimization
 *
 * This module implements adaptive performance optimization through:
 * - Hardware capability detection and characterization
 * - Dynamic algorithm selection based on mesh characteristics
 * - Runtime parameter optimization
 * - Performance prediction and adaptation
 * - Multi-objective optimization (speed vs memory vs quality)
 */

#ifndef AUTO_TUNING_SYSTEM_HPP
#define AUTO_TUNING_SYSTEM_HPP

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include "performance_profiler.hpp"
#include "memory/memory_optimization_system.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>
#include <atomic>
#include <thread>
#include <chrono>

namespace turbo_snail {
namespace optimization {

/**
 * @brief Hardware capability profile
 */
struct HardwareProfile {
    // CPU capabilities
    int cpu_cores = 1;
    int cpu_threads = 1;
    bool cpu_has_avx = false;
    bool cpu_has_avx2 = false;
    bool cpu_has_avx512 = false;
    size_t cpu_cache_l1 = 0;    // KB
    size_t cpu_cache_l2 = 0;    // KB
    size_t cpu_cache_l3 = 0;    // KB
    double cpu_frequency_ghz = 1.0;

    // GPU capabilities
    bool gpu_available = false;
    size_t gpu_memory_mb = 0;
    int gpu_compute_units = 0;
    int gpu_clock_freq_mhz = 0;
    std::string gpu_vendor;
    std::string gpu_device_name;
    double gpu_bandwidth_gbps = 0.0;

    // Memory capabilities
    size_t system_memory_mb = 0;
    double memory_bandwidth_gbps = 0.0;
    size_t memory_channels = 1;

    // Performance scores (0.0 to 1.0)
    double cpu_performance_score = 0.0;
    double gpu_performance_score = 0.0;
    double memory_performance_score = 0.0;
    double overall_performance_score = 0.0;

    HardwareProfile() = default;
};

/**
 * @brief Mesh characteristic analysis
 */
struct MeshCharacteristics {
    size_t triangle_count = 0;
    size_t vertex_count = 0;
    double bounding_volume = 0.0;
    double surface_area = 0.0;
    double average_triangle_area = 0.0;
    double aspect_ratio = 1.0;  // height/width ratio
    double complexity_score = 0.0;  // 0.0 (simple) to 1.0 (complex)

    // Spatial distribution
    double z_variance = 0.0;
    double uniformity_score = 0.0;  // 0.0 (clustered) to 1.0 (uniform)
    double sparsity_score = 0.0;    // 0.0 (dense) to 1.0 (sparse)

    // Processing requirements
    size_t estimated_memory_mb = 0;
    double estimated_processing_time_sec = 0.0;

    MeshCharacteristics() = default;
};

/**
 * @brief Algorithm configuration for specific operation
 */
struct AlgorithmConfig {
    std::string algorithm_name;
    std::string operation_type;  // "intersection", "layer_gen", "contour_extraction", etc.

    // Algorithm selection
    bool use_gpu = false;
    bool use_parallel_cpu = true;
    int thread_count = 1;
    int gpu_workgroup_size = 64;

    // Optimization parameters
    double spatial_grid_size = 1.0;
    bool use_spatial_indexing = true;
    bool use_early_rejection = true;
    double early_rejection_threshold = 0.8;

    // Memory optimization
    bool use_memory_pools = true;
    bool use_streaming = false;
    size_t streaming_chunk_size = 10 * 1024 * 1024;  // 10MB
    double cache_hit_threshold = 0.7;

    // Quality/performance trade-offs
    double geometric_tolerance = 1e-9;
    bool enable_validation = true;
    bool enable_gap_filling = true;

    // Performance prediction
    double predicted_speedup = 1.0;
    double predicted_memory_usage_mb = 0.0;
    double confidence_score = 0.0;  // 0.0 to 1.0

    AlgorithmConfig() = default;
};

/**
 * @brief Performance metrics for algorithm execution
 */
struct PerformanceMetrics {
    double execution_time_sec = 0.0;
    double memory_usage_mb = 0.0;
    double cpu_utilization = 0.0;
    double gpu_utilization = 0.0;
    double memory_bandwidth_utilization = 0.0;

    // Quality metrics
    double geometric_accuracy = 1.0;  // 0.0 to 1.0
    double contour_quality_score = 1.0;
    int gap_repairs_made = 0;

    // Efficiency metrics
    double speedup_vs_baseline = 1.0;
    double memory_efficiency = 1.0;
    double computational_efficiency = 1.0;

    PerformanceMetrics() = default;
};

/**
 * @brief Auto-tuning configuration
 */
struct AutoTuningConfig {
    // Learning parameters
    bool enable_learning = true;
    bool enable_prediction = true;
    bool enable_adaptation = true;

    // Exploration vs exploitation
    double exploration_rate = 0.2;  // 0.0 (pure exploitation) to 1.0 (pure exploration)
    int min_samples_for_learning = 5;
    int max_history_size = 1000;

    // Performance goals
    double target_speedup = 2.0;
    double max_memory_overhead = 0.5;  // 50% overhead allowed
    double min_quality_threshold = 0.9;

    // Adaptation thresholds
    double performance_change_threshold = 0.1;  // 10% change triggers re-tuning
    double confidence_threshold = 0.7;  // Minimum confidence for predictions

    AutoTuningConfig() = default;
};

/**
 * @brief Auto-Tuning System for Dynamic Performance Optimization
 *
 * This system analyzes hardware capabilities, mesh characteristics, and runtime
 * performance to automatically select and configure optimal algorithms for
 * each operation in the slicing pipeline.
 */
class AutoTuningSystem {
public:
    explicit AutoTuningSystem(const AutoTuningConfig& config = AutoTuningConfig());
    ~AutoTuningSystem();

    // System initialization
    void initialize();
    void shutdown();

    // Hardware and mesh analysis
    HardwareProfile detect_hardware_capabilities();
    MeshCharacteristics analyze_mesh(const geometry::Mesh& mesh);

    // Algorithm optimization
    AlgorithmConfig optimize_for_intersection(const geometry::Mesh& mesh, double z_height);
    AlgorithmConfig optimize_for_layer_generation(const geometry::Mesh& mesh,
                                               const std::vector<double>& layer_heights);
    AlgorithmConfig optimize_for_contour_extraction(const std::vector<geometry::LineSegment2D>& segments);

    // Performance tracking and learning
    void record_performance(const AlgorithmConfig& config,
                          const PerformanceMetrics& metrics,
                          const MeshCharacteristics& mesh_chars);

    // Dynamic adaptation
    bool should_reconfigure(const std::string& operation_type);
    AlgorithmConfig get_adaptive_config(const std::string& operation_type,
                                       const MeshCharacteristics& mesh_chars);

    // Prediction and analysis
    double predict_performance(const AlgorithmConfig& config,
                             const MeshCharacteristics& mesh_chars);
    std::vector<AlgorithmConfig> generate_candidate_configs(const std::string& operation_type,
                                                          const MeshCharacteristics& mesh_chars);

    // System control
    void set_config(const AutoTuningConfig& config);
    const AutoTuningConfig& get_config() const;

    // Statistics and reporting
    void print_tuning_report();
    void save_learning_data(const std::string& filename);
    void load_learning_data(const std::string& filename);

    // Real-time monitoring
    void start_monitoring();
    void stop_monitoring();
    void set_performance_callback(std::function<void(const std::string&, double)> callback);

private:
    // Core configuration
    AutoTuningConfig config_;
    HardwareProfile hardware_profile_;
    std::atomic<bool> initialized_{false};
    std::atomic<bool> monitoring_{false};

    // Learning and prediction data
    struct PerformanceRecord {
        AlgorithmConfig config;
        PerformanceMetrics metrics;
        MeshCharacteristics mesh_chars;
        std::chrono::steady_clock::time_point timestamp;

        PerformanceRecord() = default;
        PerformanceRecord(const AlgorithmConfig& c, const PerformanceMetrics& m,
                         const MeshCharacteristics& mc)
            : config(c), metrics(m), mesh_chars(mc),
              timestamp(std::chrono::steady_clock::now()) {}
    };

    std::vector<PerformanceRecord> performance_history_;
    std::unordered_map<std::string, std::vector<PerformanceRecord>> operation_history_;

    // Optimization models
    struct PerformanceModel {
        std::vector<double> coefficients;  // Model coefficients
        double accuracy_score = 0.0;
        int sample_count = 0;
        std::chrono::steady_clock::time_point last_updated;

        PerformanceModel() = default;
    };

    std::unordered_map<std::string, PerformanceModel> performance_models_;

    // Background processes
    std::thread monitoring_thread_;
    std::thread learning_thread_;
    std::atomic<bool> stop_monitoring_{false};
    std::atomic<bool> stop_learning_{false};

    // Callbacks
    std::function<void(const std::string&, double)> performance_callback_;

    // Internal methods
    void detect_cpu_capabilities(HardwareProfile& profile);
    void detect_gpu_capabilities(HardwareProfile& profile);
    void detect_memory_capabilities(HardwareProfile& profile);

    void calculate_performance_scores(HardwareProfile& profile);

    // Mesh analysis
    double calculate_mesh_complexity(const geometry::Mesh& mesh);
    double calculate_spatial_distribution(const geometry::Mesh& mesh);
    size_t estimate_memory_requirements(const geometry::Mesh& mesh);

    // Algorithm selection
    AlgorithmConfig create_baseline_config(const std::string& operation_type);
    AlgorithmConfig create_gpu_config(const std::string& operation_type);
    AlgorithmConfig create_parallel_config(const std::string& operation_type);
    AlgorithmConfig create_memory_optimized_config(const std::string& operation_type);

    // Learning and prediction
    void update_performance_models();
    double predict_execution_time(const AlgorithmConfig& config,
                                const MeshCharacteristics& mesh_chars);
    double predict_memory_usage(const AlgorithmConfig& config,
                              const MeshCharacteristics& mesh_chars);

    // Optimization algorithms
    AlgorithmConfig genetic_algorithm_optimization(const std::string& operation_type,
                                                 const MeshCharacteristics& mesh_chars);
    AlgorithmConfig bayesian_optimization(const std::string& operation_type,
                                       const MeshCharacteristics& mesh_chars);

    // Exploration strategies
    AlgorithmConfig explore_new_config(const std::string& operation_type,
                                     const MeshCharacteristics& mesh_chars);
    AlgorithmConfig exploit_best_config(const std::string& operation_type,
                                      const MeshCharacteristics& mesh_chars);

    // Background processes
    void monitoring_loop();
    void learning_loop();

    // Utility methods
    double calculate_similarity(const MeshCharacteristics& m1, const MeshCharacteristics& m2);
    void prune_old_history();
    void merge_similar_records();

    // Configuration validation
    bool validate_config(const AlgorithmConfig& config);
    void apply_hardware_constraints(AlgorithmConfig& config);

    // Performance estimation
    PerformanceMetrics estimate_baseline_performance(const std::string& operation_type,
                                                 const MeshCharacteristics& mesh_chars);

    // Thread safety
    mutable std::mutex history_mutex_;
    mutable std::mutex models_mutex_;
    mutable std::mutex monitoring_mutex_;
};

// Factory functions for common configurations
AutoTuningConfig create_default_tuning_config();
AutoTuningConfig create_aggressive_tuning_config();  // Maximum performance
AutoTuningConfig create_conservative_tuning_config(); // Maximum stability
AutoTuningConfig create_balanced_tuning_config();   // Balanced approach

// Utility functions
double calculate_speedup_potential(const HardwareProfile& hardware,
                                 const MeshCharacteristics& mesh);
std::string get_hardware_summary(const HardwareProfile& profile);
std::string get_mesh_summary(const MeshCharacteristics& chars);

} // namespace optimization
} // namespace turbo_snail

#endif // AUTO_TUNING_SYSTEM_HPP