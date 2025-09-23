/**
 * @file resource_manager.hpp
 * @brief ResourceManager for filament and time estimates
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include "print_queue_types.hpp"
#include <map>
#include <mutex>
#include <atomic>
#include <vector>
#include <memory>

namespace turbo_snail {
namespace print_queue {

// =============================================================================
// Resource Configuration
// =============================================================================

/**
 * @brief Resource manager configuration
 */
struct ResourceConfig {
    // Resource limits
    std::map<ResourceType, double> max_resources;
    std::map<std::string, double> custom_resource_limits;

    // Allocation strategy
    enum class AllocationStrategy {
        FIRST_FIT,       // First available resource
        BEST_FIT,        // Best matching resource
        WORST_FIT,       // Largest available resource
        CUSTOM           // Custom allocation algorithm
    };

    AllocationStrategy strategy = AllocationStrategy::BEST_FIT;
    bool enable_reservation = true;
    bool enable_sharing = true;
    double utilization_threshold = 0.9;  // 90% utilization threshold

    // Time estimation
    bool enable_time_estimation = true;
    bool enable_learning = true;  // Learn from historical data
    double learning_rate = 0.1;

    // Monitoring
    std::chrono::seconds monitoring_interval{30};
    bool enable_alerts = true;
    double alert_threshold = 0.8;  // 80% utilization for alerts
};

// =============================================================================
// Resource Information
// =============================================================================

/**
 * @brief Resource availability information
 */
struct ResourceInfo {
    double total_amount = 0.0;
    double available_amount = 0.0;
    double reserved_amount = 0.0;
    double in_use_amount = 0.0;
    std::string unit;
    std::string description;

    // Utilization
    double get_utilization() const {
        if (total_amount <= 0.0) return 0.0;
        return (in_use_amount + reserved_amount) / total_amount;
    }

    double get_available_utilization() const {
        if (total_amount <= 0.0) return 0.0;
        return available_amount / total_amount;
    }
};

/**
 * @brief Resource allocation record
 */
struct ResourceAllocation {
    std::string allocation_id;
    std::string job_id;
    ResourceType resource_type;
    std::string resource_id;
    double amount = 0.0;
    std::string unit;

    std::chrono::system_clock::time_point allocated_at;
    std::chrono::system_clock::time_point expires_at;
    bool is_active = false;

    // Reservation
    bool is_reserved = false;
    std::chrono::system_clock::time_point reserved_until;

    // Priority and sharing
    int priority = 5;
    bool can_share = false;
    std::vector<std::string> shared_with_jobs;
};

// =============================================================================
// Resource Manager Class
// =============================================================================

/**
 * @brief Resource management system for print queue
 *
 * Features:
 * - Multi-type resource management (filament, time, disk space, etc.)
 * - Advanced allocation strategies (first-fit, best-fit, etc.)
 * - Resource reservation and sharing
 * - Time estimation with learning capabilities
 * - Real-time monitoring and alerting
 * - Load balancing and optimization
 */
class ResourceManager {
public:
    static ResourceManager& instance();

    // =============================================================================
    // Lifecycle Management
    // =============================================================================

    bool initialize(const ResourceConfig& config = ResourceConfig());
    void shutdown();
    bool is_running() const;

    // =============================================================================
    // Resource Management
    // =============================================================================

    /**
     * @brief Add a resource type
     * @param type Resource type
     * @param total_amount Total available amount
     * @param unit Unit of measurement
     * @param description Resource description
     * @return True if resource was added
     */
    bool add_resource(ResourceType type, double total_amount, const std::string& unit,
                     const std::string& description = "");

    /**
     * @brief Add a custom resource
     * @param resource_id Unique resource identifier
     * @param total_amount Total available amount
     * @param unit Unit of measurement
     * @param description Resource description
     * @return True if resource was added
     */
    bool add_custom_resource(const std::string& resource_id, double total_amount,
                             const std::string& unit, const std::string& description = "");

    /**
     * @brief Remove a resource
     * @param type Resource type
     * @return True if resource was removed
     */
    bool remove_resource(ResourceType type);

    /**
     * @brief Remove a custom resource
     * @param resource_id Resource ID
     * @return True if resource was removed
     */
    bool remove_custom_resource(const std::string& resource_id);

    // =============================================================================
    // Resource Allocation
    // =============================================================================

    /**
     * @brief Allocate resources for a job
     * @param job_id Job requiring resources
     * @param requirements List of resource requirements
     * @return True if all resources were allocated
     */
    bool allocate_resources(const std::string& job_id,
                           const std::vector<ResourceRequirement>& requirements);

    /**
     * @brief Release resources allocated to a job
     * @param job_id Job releasing resources
     */
    void release_resources(const std::string& job_id);

    /**
     * @brief Reserve resources for a future job
     * @param job_id Job to reserve for
     * @param requirements Resource requirements
     * @param duration Reservation duration
     * @return True if resources were reserved
     */
    bool reserve_resources(const std::string& job_id,
                          const std::vector<ResourceRequirement>& requirements,
                          const std::chrono::seconds& duration);

    /**
     * @brief Check resource availability
     * @param requirements Resource requirements to check
     * @return True if resources are available
     */
    bool check_availability(const std::vector<ResourceRequirement>& requirements) const;

    /**
     * @brief Get resource information
     * @param type Resource type
     * @return Resource information
     */
    ResourceInfo get_resource_info(ResourceType type) const;

    /**
     * @brief Get custom resource information
     * @param resource_id Resource ID
     * @return Resource information
     */
    ResourceInfo get_custom_resource_info(const std::string& resource_id) const;

    // =============================================================================
    // Time Estimation
    // =============================================================================

    /**
     * @brief Estimate time required for job
     * @param job_id Job to estimate
     * @return Estimated time in seconds
     */
    std::chrono::seconds estimate_job_time(const std::string& job_id) const;

    /**
     * @brief Estimate time for specific requirements
     * @param requirements Resource requirements
     * @return Estimated time in seconds
     */
    std::chrono::seconds estimate_time(const std::vector<ResourceRequirement>& requirements) const;

    /**
     * @brief Update time estimation based on actual data
     * @param job_id Job that completed
     * @param actual_time Actual time taken
     */
    void update_time_estimation(const std::string& job_id, const std::chrono::seconds& actual_time);

    // =============================================================================
    // Load Balancing
    // =============================================================================

    /**
     * @brief Balance resource load across jobs
     */
    void balance_load();

    /**
     * @brief Optimize resource allocation
     */
    void optimize_allocation();

    /**
     * @brief Get resource utilization report
     */
    std::map<ResourceType, double> get_utilization_report() const;

    // =============================================================================
    // Monitoring and Alerting
    // =============================================================================

    using ResourceAlertCallback = std::function<void(ResourceType, double, const std::string&)>;

    /**
     * @brief Set resource alert callback
     */
    void set_alert_callback(ResourceAlertCallback callback);

    /**
     * @brief Check for resource alerts
     */
    void check_alerts();

    // =============================================================================
    // Configuration
    // =============================================================================

    void update_config(const ResourceConfig& config);
    ResourceConfig get_config() const;

    // =============================================================================
    // Statistics and Diagnostics
    // =============================================================================

    struct ResourceStats {
        size_t total_allocations = 0;
        size_t active_allocations = 0;
        size_t failed_allocations = 0;
        double avg_allocation_time_ms = 0.0;
        std::map<ResourceType, double> resource_utilization;
        std::chrono::system_clock::time_point last_activity;
    };

    ResourceStats get_statistics() const;
    std::map<std::string, std::string> get_diagnostics() const;

    // =============================================================================
    // Advanced Features
    // =============================================================================

    /**
     * @brief Get resource allocation history
     * @param job_id Optional job ID filter
     * @return List of allocations
     */
    std::vector<ResourceAllocation> get_allocation_history(const std::string& job_id = "") const;

    /**
     * @brief Predict resource usage for future jobs
     * @param requirements Resource requirements
     * @param time_horizon Prediction time horizon
     * @return Predicted utilization
     */
    double predict_utilization(const std::vector<ResourceRequirement>& requirements,
                              const std::chrono::hours& time_horizon) const;

    /**
     * @brief Export resource state to JSON
     */
    std::string export_resource_state() const;

    /**
     * @brief Import resource state from JSON
     */
    bool import_resource_state(const std::string& json_state);

private:
    ResourceManager() = default;
    ~ResourceManager();

    // Configuration
    ResourceConfig config_;
    std::atomic<bool> running_{false};

    // Resource storage
    std::map<ResourceType, ResourceInfo> resources_;
    std::map<std::string, ResourceInfo> custom_resources_;
    mutable std::mutex resources_mutex_;

    // Allocations and reservations
    std::map<std::string, std::vector<ResourceAllocation>> job_allocations_;
    std::map<std::string, ResourceAllocation> allocations_;
    mutable std::mutex allocations_mutex_;

    // Time estimation data
    std::map<std::string, std::map<std::string, double>> time_estimates_;  // job_type -> phase -> time
    std::map<std::string, std::chrono::seconds> historical_times_;        // job_id -> actual_time
    mutable std::mutex estimation_mutex_;

    // Statistics
    ResourceStats stats_;
    mutable std::mutex stats_mutex_;

    // Alert callback
    ResourceAlertCallback alert_callback_;
    mutable std::mutex callback_mutex_;

    // Background thread
    std::thread monitoring_thread_;
    std::atomic<bool> monitoring_running_{false};

    // Private methods
    void monitoring_worker();
    bool allocate_single_resource(const std::string& job_id, const ResourceRequirement& req);
    void release_single_resource(const std::string& job_id, const ResourceRequirement& req);
    ResourceInfo* find_resource(ResourceType type, const std::string& resource_id);
    const ResourceInfo* find_resource(ResourceType type, const std::string& resource_id) const;
    bool can_allocate_resource(const ResourceRequirement& req) const;
    std::string generate_allocation_id() const;
    void update_statistics(const std::string& job_id, bool success);
    void check_resource_thresholds();
    void cleanup_expired_reservations();
    double calculate_allocation_priority(const ResourceRequirement& req,
                                        const std::string& job_id) const;
};

// =============================================================================
// Resource Estimation Helpers
// =============================================================================

/**
 * @brief Time estimation models
 */
class TimeEstimator {
public:
    /**
     * @brief Estimate slicing time
     * @param file_size_bytes Input file size
     * @param complexity Model complexity (1-10)
     * @return Estimated time in seconds
     */
    static std::chrono::seconds estimate_slicing_time(size_t file_size_bytes, int complexity = 5);

    /**
     * @brief Estimate printing time
     * @param filament_grams Filament usage in grams
     * @param layer_height_mm Layer height in mm
     * @param print_speed_mm_s Print speed in mm/s
     * @return Estimated time in seconds
     */
    static std::chrono::seconds estimate_printing_time(double filament_grams,
                                                       double layer_height_mm,
                                                       double print_speed_mm_s);

    /**
     * @brief Estimate upload time
     * @param file_size_bytes File size to upload
     * @param network_speed_mbps Network speed in Mbps
     * @return Estimated time in seconds
     */
    static std::chrono::seconds estimate_upload_time(size_t file_size_bytes, double network_speed_mbps);

    /**
     * @brief Estimate post-processing time
     * @param job_type Type of job
     * @param complexity Processing complexity (1-10)
     * @return Estimated time in seconds
     */
    static std::chrono::seconds estimate_post_processing_time(const std::string& job_type, int complexity = 5);
};

} // namespace print_queue
} // namespace turbo_snail