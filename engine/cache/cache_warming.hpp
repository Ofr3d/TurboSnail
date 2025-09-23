/**
 * @file cache_warming.hpp
 * @brief Cache warming and preloading system for TurboSnail
 */

#pragma once

#include "cache_types.hpp"
#include "cache_manager.hpp"
#include <functional>
#include <future>
#include <queue>
#include <unordered_map>
#include <vector>
#include <chrono>
#include <memory>

namespace turbo_snail {
namespace cache {

/**
 * @brief Cache warming strategies
 */
enum class WarmingStrategy {
    PRELOAD_ALL,        // Preload all available data
    PRELOAD_FREQUENT,   // Preload frequently accessed data
    PRELOAD_PREDICTIVE, // Preload predicted data
    PRELOAD_ADAPTIVE,   // Adaptive preloading based on patterns
    LAZY_LOADING       // Load on demand with background preloading
};

/**
 * @brief Cache warming priority levels
 */
enum class WarmingPriority {
    CRITICAL,   // Must load immediately
    HIGH,       // Load soon
    MEDIUM,     // Load when convenient
    LOW         // Load when system is idle
};

/**
 * @brief Warm-up task definition
 */
struct WarmUpTask {
    std::string task_id;
    CacheKey key;
    std::function<std::pair<CacheResult, std::vector<char>>()> data_generator;
    WarmingPriority priority = WarmingPriority::MEDIUM;
    std::chrono::system_clock::time_point scheduled_time;
    CacheEntryMetadata metadata;
    std::string description;
    double estimated_size_mb = 0.0;
    double estimated_time_ms = 0.0;
    bool is_background = false;
    std::vector<std::string> dependencies;

    bool operator<(const WarmUpTask& other) const {
        return priority < other.priority;
    }
};

/**
 * @brief Cache warming statistics
 */
struct WarmUpStatistics {
    size_t total_tasks_created = 0;
    size_t tasks_completed = 0;
    size_t tasks_failed = 0;
    size_t tasks_pending = 0;
    size_t tasks_in_progress = 0;

    double total_data_warmed_mb = 0.0;
    double total_warming_time_ms = 0.0;
    double average_warming_time_ms = 0.0;

    std::chrono::system_clock::time_point warming_started;
    std::chrono::system_clock::time_point warming_completed;

    std::unordered_map<WarmingPriority, size_t> tasks_by_priority;
    std::unordered_map<std::string, size_t> tasks_by_content_type;

    double completion_rate() const {
        return total_tasks_created > 0 ?
            static_cast<double>(tasks_completed) / total_tasks_created : 0.0;
    }

    double success_rate() const {
        size_t total_attempted = tasks_completed + tasks_failed;
        return total_attempted > 0 ?
            static_cast<double>(tasks_completed) / total_attempted : 0.0;
    }
};

/**
 * @brief Cache warming configuration
 */
struct WarmUpConfig {
    WarmingStrategy strategy = WarmingStrategy::PRELOAD_ADAPTIVE;
    bool enable_background_warming = true;
    bool enable_startup_warming = true;
    bool enable_idle_warming = true;

    size_t max_concurrent_tasks = 4;
    size_t max_memory_usage_mb = 1024; // 1GB for warming
    double max_warming_time_seconds = 300.0; // 5 minutes

    std::chrono::seconds warming_interval = std::chrono::seconds(60);
    std::chrono::seconds idle_threshold = std::chrono::seconds(30);

    // Prioritization settings
    double priority_weight = 0.4;
    double frequency_weight = 0.3;
    double recency_weight = 0.2;
    double size_weight = 0.1;

    // Content type preferences
    std::unordered_map<CacheContentType, double> content_type_priorities = {
        {CacheContentType::MESH_DATA, 0.9},
        {CacheContentType::GEOMETRIC_COMPUTE, 0.8},
        {CacheContentType::SLICING_RESULTS, 0.7},
        {CacheContentType::INFILL_PATTERNS, 0.6},
        {CacheContentType::SUPPORT_STRUCTURES, 0.5},
        {CacheContentType::CONFIG_DATA, 0.4},
        {CacheContentType::GENERIC, 0.3}
    };
};

/**
 * @brief Cache warming and preloading manager
 *
 * Features:
 * - Intelligent cache warming based on usage patterns
 * - Background preloading with priority management
 * - Startup and idle-time warming strategies
 * - Performance monitoring and adaptive optimization
 */
class CacheWarmer {
public:
    /**
     * @brief Task priority queue with custom comparator
     */
    class TaskQueue {
    public:
        void push(const WarmUpTask& task);
        WarmUpTask pop();
        bool empty() const;
        size_t size() const;
        void clear();

        std::vector<WarmUpTask> get_tasks() const;
        void remove_task(const std::string& task_id);

    private:
        std::priority_queue<WarmUpTask> queue_;
        std::unordered_map<std::string, WarmUpTask> task_map_;
        mutable std::mutex mutex_;
    };

    /**
     * @brief Usage pattern analyzer for predictive warming
     */
    class PatternAnalyzer {
    public:
        void record_access(const CacheKey& key, CacheContentType content_type, double access_time_ms);
        std::vector<CacheKey> predict_frequent_accesses(size_t limit = 100) const;
        std::vector<CacheKey> predict_temporal_accesses(size_t limit = 100) const;
        double get_access_frequency(const CacheKey& key) const;
        double get_temporal_score(const CacheKey& key) const;
        void cleanup_old_patterns();

    private:
        struct AccessRecord {
            CacheKey key;
            CacheContentType content_type;
            std::chrono::system_clock::time_point access_time;
            double access_time_ms;
        };

        mutable std::mutex mutex_;
        std::vector<AccessRecord> access_history_;
        std::unordered_map<CacheKey, size_t> access_counts_;
        std::unordered_map<CacheKey, double> temporal_scores_;
    };

    /**
     * @brief Resource monitor for system load awareness
     */
    class ResourceMonitor {
    public:
        bool is_system_idle() const;
        double get_cpu_usage() const;
        double get_memory_usage() const;
        double get_disk_usage(const std::filesystem::path& path) const;
        bool can_start_warming_task() const;

    private:
        mutable std::mutex mutex_;
        std::chrono::steady_clock::time_point last_check_;
        double cached_cpu_usage_ = 0.0;
        double cached_memory_usage_ = 0.0;
    };

    /**
     * @brief Construct a new Cache Warmer
     */
    CacheWarmer(const WarmUpConfig& config = WarmUpConfig{});

    /**
     * @brief Destroy the Cache Warmer
     */
    ~CacheWarmer();

    // Core warming operations
    void start_warming();
    void stop_warming();
    void schedule_warm_up_task(const WarmUpTask& task);
    void cancel_warm_up_task(const std::string& task_id);

    // High-level warming strategies
    void warm_up_cache_startup();
    void warm_up_frequent_items();
    void warm_up_predicted_items();
    void warm_up_content_type(CacheContentType content_type, size_t limit = 50);

    // Configuration and control
    void set_config(const WarmUpConfig& config);
    WarmUpConfig get_config() const;
    void set_cache_manager(std::weak_ptr<CacheManager<std::vector<char>>> cache_manager);

    // Statistics and monitoring
    WarmUpStatistics get_statistics() const;
    void reset_statistics();
    std::vector<WarmUpTask> get_pending_tasks() const;
    std::vector<WarmUpTask> get_completed_tasks() const;

    // Adaptive optimization
    void optimize_warming_strategy();
    void analyze_warming_effectiveness();
    void adjust_priorities_dynamically();

    // Manual control
    void pause_warming();
    void resume_warming();
    void force_warm_up_task(const WarmUpTask& task);
    void clear_pending_tasks();

private:
    WarmUpConfig config_;
    std::weak_ptr<CacheManager<std::vector<char>>> cache_manager_;

    // Task management
    TaskQueue task_queue_;
    std::unordered_map<std::string, WarmUpTask> completed_tasks_;
    std::unordered_map<std::string, WarmUpTask> failed_tasks_;

    // Workers and threads
    std::vector<std::thread> worker_threads_;
    std::thread monitoring_thread_;
    std::thread idle_detection_thread_;

    // Synchronization
    std::atomic<bool> warming_running_{false};
    std::atomic<bool> warming_paused_{false};
    mutable std::mutex warming_mutex_;
    std::condition_variable task_condition_;

    // Analytics
    std::unique_ptr<PatternAnalyzer> pattern_analyzer_;
    std::unique_ptr<ResourceMonitor> resource_monitor_;
    WarmUpStatistics statistics_;

    // Private methods
    void worker_function(size_t worker_id);
    void monitoring_function();
    void idle_detection_function();

    void execute_task(const WarmUpTask& task);
    void handle_task_completion(const WarmUpTask& task, bool success);
    void schedule_next_tasks();

    double calculate_task_priority(const WarmUpTask& task) const;
    bool should_execute_task(const WarmUpTask& task) const;
    void update_statistics(const WarmUpTask& task, bool success, double execution_time_ms);

    // Task generation helpers
    std::vector<WarmUpTask> generate_frequent_access_tasks() const;
    std::vector<WarmUpTask> generate_predicted_access_tasks() const;
    std::vector<WarmUpTask> generate_content_type_tasks(CacheContentType content_type) const;

    // Resource management
    bool check_resources_available(const WarmUpTask& task) const;
    void wait_for_resources();
    void log_resource_usage();
};

/**
 * @brief Factory function to create cache warmer
 */
std::unique_ptr<CacheWarmer> create_cache_warmer(
    const WarmUpConfig& config = WarmUpConfig{}
);

/**
 * @brief Helper functions for common warming scenarios
 */
namespace warming_helpers {

// Mesh data warming
WarmUpTask create_mesh_warming_task(
    const std::filesystem::path& mesh_file,
    const std::string& operation_name,
    WarmingPriority priority = WarmingPriority::MEDIUM
);

// Geometric computation warming
WarmUpTask create_geometric_warming_task(
    const std::string& computation_type,
    const std::vector<double>& parameters,
    WarmingPriority priority = WarmingPriority::MEDIUM
);

// Slicing results warming
WarmUpTask create_slicing_warming_task(
    const std::filesystem::path& mesh_file,
    double layer_height,
    WarmingPriority priority = WarmingPriority::MEDIUM
);

// Configuration warming
WarmUpTask create_config_warming_task(
    const std::string& config_category,
    const std::vector<std::string>& settings,
    WarmingPriority priority = WarmingPriority::MEDIUM
);

// Batch warming setup
std::vector<WarmUpTask> create_batch_warming_tasks(
    const std::vector<std::filesystem::path>& mesh_files,
    const std::vector<std::string>& operations,
    WarmingPriority base_priority = WarmingPriority::MEDIUM
);

} // namespace warming_helpers

} // namespace cache
} // namespace turbo_snail

#include "cache_warming.ipp" // Implementation file