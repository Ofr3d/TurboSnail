#pragma once
#include "../geometry/mesh_plane_intersection.hpp"
#include "../../algorithms/width_distribution/physics_validator.hpp"
#include "../../algorithms/width_distribution/physics_failure_predictor.hpp"
#include <thread>
#include <future>
#include <atomic>
#include <vector>
#include <memory>
#include <queue>
#include <mutex>
#include <condition_variable>

namespace mako::core::performance {

// High-performance parallel physics validation engine
class ParallelPhysicsEngine {
public:
    struct PhysicsTask {
        enum Type {
            THERMAL_ANALYSIS,
            WARPING_PREDICTION,
            SUPPORT_VALIDATION,
            ADHESION_ANALYSIS,
            DIMENSIONAL_CHECK,
            FAILURE_PREDICTION
        };
        
        Type task_type;
        std::shared_ptr<void> input_data;
        std::promise<std::shared_ptr<void>> result_promise;
        uint64_t task_id;
        int priority = 0; // Higher = more urgent
    };
    
    struct PerformanceMetrics {
        std::atomic<uint64_t> tasks_completed{0};
        std::atomic<uint64_t> total_processing_time_us{0};
        std::atomic<uint64_t> cache_hits{0};
        std::atomic<uint64_t> cache_misses{0};
        std::atomic<double> average_task_time_us{0.0};
        std::atomic<int> active_threads{0};
        std::atomic<int> queue_size{0};
    };
    
    struct ThreadPoolConfig {
        int num_physics_threads = 0;        // 0 = auto-detect
        int num_thermal_threads = 0;        // 0 = auto-detect  
        int num_prediction_threads = 0;     // 0 = auto-detect
        bool enable_hyperthreading = true;
        bool enable_numa_optimization = true;
        int max_queue_size = 10000;
        bool enable_work_stealing = true;
    };

private:
    // Specialized thread pools for different physics domains
    class PhysicsThreadPool {
    public:
        PhysicsThreadPool(int thread_count, const std::string& pool_name);
        ~PhysicsThreadPool();
        
        template<typename F, typename... Args>
        auto enqueue(F&& f, Args&&... args) 
            -> std::future<typename std::result_of<F(Args...)>::type>;
        
        void set_thread_affinity(bool enable_affinity);
        void shutdown();
        
        int get_queue_size() const { return m_queue_size.load(); }
        int get_active_threads() const { return m_active_threads.load(); }
        
    private:
        std::vector<std::thread> m_workers;
        std::queue<std::function<void()>> m_tasks;
        std::mutex m_queue_mutex;
        std::condition_variable m_condition;
        std::atomic<bool> m_stop{false};
        std::atomic<int> m_queue_size{0};
        std::atomic<int> m_active_threads{0};
        std::string m_pool_name;
        
        void worker_thread(int thread_id);
    };

public:
    explicit ParallelPhysicsEngine(const ThreadPoolConfig& config = {});
    ~ParallelPhysicsEngine();
    
    // High-level parallel physics validation
    std::future<algorithms::PhysicsValidationResult> validate_physics_parallel(
        const algorithms::PrintingConditions& conditions,
        double width,
        double nozzle_diameter
    );
    
    std::future<algorithms::PhysicsFailurePredictor::PredictionResult> predict_failures_parallel(
        const algorithms::PhysicsFailurePredictor::PrintGeometry& geometry,
        const algorithms::PrintingConditions& conditions,
        const algorithms::PhysicsFailurePredictor::EnvironmentalFactors& environment = {}
    );
    
    // Batch processing for multiple parts/layers
    std::vector<std::future<algorithms::PhysicsValidationResult>> validate_batch_parallel(
        const std::vector<algorithms::PrintingConditions>& conditions_batch,
        const std::vector<double>& widths,
        const std::vector<double>& nozzle_diameters
    );
    
    // Real-time layer-by-layer validation during slicing
    std::future<std::vector<algorithms::ThermalField>> analyze_layers_parallel(
        const std::vector<algorithms::PrintingConditions>& layer_conditions,
        int start_layer,
        int end_layer
    );
    
    // Advanced memory-efficient processing for massive models
    struct StreamingValidation {
        std::atomic<bool> is_complete{false};
        std::atomic<double> progress{0.0};
        std::atomic<int> layers_processed{0};
        std::vector<algorithms::FailurePrediction> critical_issues;
        std::mutex issues_mutex;
    };
    
    std::shared_ptr<StreamingValidation> validate_massive_model_streaming(
        const std::string& model_path,
        const algorithms::PrintingConditions& conditions,
        std::function<void(const algorithms::PhysicsValidationResult&, int)> layer_callback = nullptr
    );
    
    // Performance optimization and monitoring
    void optimize_for_hardware();
    void enable_gpu_acceleration(bool enable = true);
    void set_memory_limit(size_t max_memory_mb);
    
    PerformanceMetrics get_performance_metrics() const { return m_metrics; }
    void reset_metrics();
    
    // Cache management for repeated calculations
    void enable_result_caching(bool enable = true, size_t max_cache_size_mb = 512);
    void clear_cache();
    double get_cache_hit_rate() const;
    
    // Advanced scheduling and priority management
    void set_task_priority_weights(
        double thermal_weight = 1.0,
        double warping_weight = 1.2,
        double support_weight = 0.8,
        double adhesion_weight = 1.0
    );
    
    // Emergency shutdown and cleanup
    void emergency_shutdown(int timeout_ms = 5000);
    bool is_healthy() const;
    
private:
    // Thread pools for different physics domains
    std::unique_ptr<PhysicsThreadPool> m_thermal_pool;
    std::unique_ptr<PhysicsThreadPool> m_mechanical_pool;
    std::unique_ptr<PhysicsThreadPool> m_prediction_pool;
    std::unique_ptr<PhysicsThreadPool> m_general_pool;
    
    // Performance monitoring
    mutable PerformanceMetrics m_metrics;
    std::chrono::high_resolution_clock::time_point m_start_time;
    
    // Caching system
    struct CacheEntry {
        std::vector<uint8_t> input_hash;
        std::shared_ptr<void> result;
        std::chrono::time_point<std::chrono::steady_clock> timestamp;
        size_t access_count = 0;
    };
    
    mutable std::unordered_map<uint64_t, CacheEntry> m_result_cache;
    mutable std::mutex m_cache_mutex;
    std::atomic<bool> m_caching_enabled{false};
    std::atomic<size_t> m_max_cache_size{512 * 1024 * 1024}; // 512MB default
    
    // Hardware optimization
    struct HardwareInfo {
        int cpu_cores;
        int logical_cores;
        bool has_avx2;
        bool has_avx512;
        size_t l3_cache_size;
        bool has_numa;
        bool has_gpu;
        std::string gpu_info;
    } m_hardware_info;
    
    // Task scheduling
    struct TaskScheduler {
        std::priority_queue<PhysicsTask> high_priority_queue;
        std::queue<PhysicsTask> normal_priority_queue;
        std::mutex scheduler_mutex;
        std::condition_variable scheduler_cv;
        std::atomic<uint64_t> next_task_id{1};
        
        // Priority weights
        double thermal_weight = 1.0;
        double warping_weight = 1.2;
        double support_weight = 0.8;
        double adhesion_weight = 1.0;
    } m_scheduler;
    
    // Configuration
    ThreadPoolConfig m_config;
    std::atomic<bool> m_gpu_acceleration{false};
    std::atomic<size_t> m_memory_limit{0}; // 0 = no limit
    std::atomic<bool> m_shutdown_requested{false};
    
    // Private methods
    void detect_hardware_capabilities();
    void initialize_thread_pools();
    void optimize_thread_affinity();
    
    uint64_t calculate_input_hash(const void* data, size_t size) const;
    template<typename T>
    std::shared_ptr<T> get_cached_result(uint64_t hash) const;
    template<typename T>
    void cache_result(uint64_t hash, std::shared_ptr<T> result);
    
    void update_performance_metrics(
        uint64_t processing_time_us,
        bool cache_hit = false
    );
    
    // Specialized physics computation methods
    algorithms::ThermalField compute_thermal_field_optimized(
        const algorithms::PrintingConditions& conditions,
        double layer_number,
        double total_layers
    );
    
    double compute_warping_risk_vectorized(
        const algorithms::PhysicsFailurePredictor::PrintGeometry& geometry,
        const algorithms::PrintingConditions& conditions,
        const algorithms::PhysicsFailurePredictor::EnvironmentalFactors& environment
    );
    
    // Memory management for large models
    class MemoryPool {
    public:
        MemoryPool(size_t initial_size = 64 * 1024 * 1024); // 64MB
        ~MemoryPool();
        
        void* allocate(size_t size, size_t alignment = 8);
        void deallocate(void* ptr);
        void reset();
        
        size_t get_allocated_size() const { return m_allocated.load(); }
        size_t get_peak_usage() const { return m_peak_usage.load(); }
        
    private:
        std::vector<std::unique_ptr<uint8_t[]>> m_blocks;
        std::atomic<size_t> m_allocated{0};
        std::atomic<size_t> m_peak_usage{0};
        std::mutex m_pool_mutex;
        
        struct FreeBlock {
            void* ptr;
            size_t size;
        };
        std::vector<FreeBlock> m_free_blocks;
    };
    
    std::unique_ptr<MemoryPool> m_memory_pool;
};

// Utility functions for performance optimization
namespace physics_performance_utils {
    
    // SIMD-optimized vector operations
    void vectorized_thermal_calculation(
        const float* temperatures,
        const float* gradients,
        float* stress_output,
        size_t count
    );
    
    void vectorized_warping_analysis(
        const float* dimensions,
        const float* thermal_coeffs,
        float* warping_risks,
        size_t count
    );
    
    // Cache-friendly data layouts
    struct AlignedThermalData {
        alignas(32) float temperatures[8];
        alignas(32) float gradients[8];
        alignas(32) float cooling_rates[8];
        alignas(32) float stress_factors[8];
    };
    
    // Hardware detection utilities
    bool has_avx2_support();
    bool has_avx512_support();
    int get_optimal_thread_count(const std::string& workload_type);
    size_t get_l3_cache_size();
    
    // Memory access pattern optimization
    template<typename T>
    void prefetch_data(const T* data, size_t count);
    
    void optimize_memory_layout_for_sequential_access(
        void* data, 
        size_t element_size, 
        size_t count
    );
}

} // namespace mako::core::performance