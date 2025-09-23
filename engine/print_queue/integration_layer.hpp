/**
 * @file integration_layer.hpp
 * @brief Integration layer with existing SlicerApp and printer systems
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include "print_queue_types.hpp"
#include "queue_manager.hpp"
#include "job_scheduler_executor.hpp"
#include "resource_manager.hpp"
#include "queue_persistence.hpp"
#include <memory>
#include <functional>

namespace turbo_snail {
namespace print_queue {

// =============================================================================
// Forward Declarations
// =============================================================================

namespace application {
    class TurboSnailApp;
}

namespace printer {
    class IPrinter;
    class PrinterConnectionManager;
}

namespace output {
    class PrinterConnectivity;
}

// =============================================================================
// Integration Configuration
// =============================================================================

/**
 * @brief Integration configuration
 */
struct IntegrationConfig {
    // Slicer integration
    bool enable_slicer_integration = true;
    std::string slicer_api_endpoint = "http://localhost:8080";
    std::chrono::seconds slicer_timeout{30};
    bool enable_async_slicing = true;

    // Printer integration
    bool enable_printer_integration = true;
    bool enable_auto_discovery = true;
    std::chrono::seconds printer_health_check_interval{60};
    bool enable_failover_printers = true;

    // Queue integration
    bool enable_queue_monitoring = true;
    std::chrono::seconds queue_sync_interval{10};
    bool enable_auto_queue_management = true;

    // Resource integration
    bool enable_resource_monitoring = true;
    std::chrono::seconds resource_update_interval{30};
    bool enable_predictive_resource_allocation = true;

    // Event handling
    bool enable_event_bridging = true;
    bool enable_real_time_updates = true;
    std::chrono::seconds event_debounce_time{1};
};

// =============================================================================
// Integration Events
// =============================================================================

/**
 * @brief Integration event types
 */
enum class IntegrationEventType {
    SLICER_JOB_COMPLETED,
    SLICER_JOB_FAILED,
    PRINTER_JOB_STARTED,
    PRINTER_JOB_PROGRESS,
    PRINTER_JOB_COMPLETED,
    PRINTER_JOB_FAILED,
    PRINTER_STATUS_CHANGED,
    PRINTER_DISCOVERED,
    PRINTER_LOST,
    RESOURCE_UPDATED,
    QUEUE_UPDATED,
    ERROR_OCCURRED,
    WARNING_OCCURRED
};

// =============================================================================
// Integration Event Data
// =============================================================================

/**
 * @brief Integration event information
 */
struct IntegrationEvent {
    IntegrationEventType type;
    std::string source_system;  // "slicer", "printer", "queue", "resource"
    std::string event_id;
    std::string job_id;
    std::string printer_id;
    std::string message;
    std::chrono::system_clock::time_point timestamp;
    std::map<std::string, std::string> data;
    double progress = 0.0;
    bool is_critical = false;
};

// =============================================================================
// Integration Interface Classes
// =============================================================================

/**
 * @brief Slicer integration interface
 */
class ISlicerIntegration {
public:
    virtual ~ISlicerIntegration() = default;

    // Job operations
    virtual bool slice_job(const std::string& job_id, const SlicingConfig& config) = 0;
    virtual bool cancel_slicing(const std::string& job_id) = 0;
    virtual bool get_slicing_status(const std::string& job_id, double& progress, std::string& status) = 0;
    virtual std::string get_sliced_output_path(const std::string& job_id) = 0;

    // Configuration
    virtual bool validate_slicing_config(const SlicingConfig& config) = 0;
    virtual std::vector<std::string> get_available_profiles() = 0;
    virtual std::vector<std::string> get_available_materials() = 0;

    // Capabilities
    virtual bool supports_async_slicing() const = 0;
    virtual bool supports_multi_material() const = 0;
    virtual bool supports_ai_optimization() const = 0;
};

// =============================================================================
// Printer Integration Interface
// =============================================================================

/**
 * @brief Printer integration interface
 */
class IPrinterIntegration {
public:
    virtual ~IPrinterIntegration() = default;

    // Printer management
    virtual std::vector<std::string> get_available_printers() = 0;
    virtual bool connect_printer(const std::string& printer_id) = 0;
    virtual bool disconnect_printer(const std::string& printer_id) = 0;
    virtual bool is_printer_connected(const std::string& printer_id) = 0;
    virtual bool get_printer_status(const std::string& printer_id, std::map<std::string, std::string>& status) = 0;

    // Job operations
    virtual bool send_job_to_printer(const std::string& job_id, const std::string& printer_id,
                                    const std::string& gcode_path) = 0;
    virtual bool start_printing(const std::string& printer_id) = 0;
    virtual bool pause_printing(const std::string& printer_id) = 0;
    virtual bool resume_printing(const std::string& printer_id) = 0;
    virtual bool cancel_printing(const std::string& printer_id) = 0;

    // Monitoring
    virtual bool start_job_monitoring(const std::string& printer_id, const std::string& job_id) = 0;
    virtual bool stop_job_monitoring(const std::string& printer_id) = 0;
    virtual bool get_print_progress(const std::string& printer_id, double& progress,
                                    std::string& status) = 0;

    // Capabilities
    virtual bool supports_timelapse(const std::string& printer_id) const = 0;
    virtual bool supports_camera(const std::string& printer_id) const = 0;
    virtual bool supports_remote_control(const std::string& printer_id) const = 0;
};

// =============================================================================
// Main Integration Layer
// =============================================================================

/**
 * @brief Comprehensive integration layer for print queue system
 *
 * Features:
 * - Seamless integration with SlicerApp for job processing
 * - Printer connectivity and management
 * - Resource monitoring and allocation
 * - Event-driven architecture with real-time updates
 * - Failover and error recovery
 * - Performance optimization and load balancing
 */
class PrintQueueIntegration {
public:
    using IntegrationEventCallback = std::function<void(const IntegrationEvent&)>;

    // =============================================================================
    // Lifecycle Management
    // =============================================================================

    static PrintQueueIntegration& instance();

    /**
     * @brief Initialize the integration layer
     * @param config Integration configuration
     * @param slicer_app Reference to main application
     * @return True if initialization successful
     */
    bool initialize(const IntegrationConfig& config = IntegrationConfig(),
                   application::TurboSnailApp* slicer_app = nullptr);

    /**
     * @brief Shutdown the integration layer
     */
    void shutdown();

    /**
     * @brief Check if integration layer is running
     */
    bool is_running() const;

    // =============================================================================
    // Slicer Integration
    // =============================================================================

    /**
     * @brief Submit job to slicer
     * @param job Job to slice
     * @return True if job was submitted successfully
     */
    bool submit_to_slicer(const PrintJob& job);

    /**
     * @brief Cancel slicing job
     * @param job_id Job ID to cancel
     * @return True if cancellation was successful
     */
    bool cancel_slicing_job(const std::string& job_id);

    /**
     * @brief Get slicing progress
     * @param job_id Job ID
     * @param progress Output progress (0.0-1.0)
     * @param status Output status message
     * @return True if progress was retrieved
     */
    bool get_slicing_progress(const std::string& job_id, double& progress, std::string& status);

    // =============================================================================
    // Printer Integration
    // =============================================================================

    /**
     * @brief Assign job to printer
     * @param job_id Job ID to assign
     * @param printer_id Printer ID to assign to
     * @return True if assignment was successful
     */
    bool assign_to_printer(const std::string& job_id, const std::string& printer_id);

    /**
     * @brief Find best printer for job
     * @param job Job to find printer for
     * @return Best printer ID (empty if none available)
     */
    std::string find_best_printer(const PrintJob& job);

    /**
     * @brief Get printer load information
     * @return Map of printer_id -> load_percentage
     */
    std::map<std::string, double> get_printer_loads() const;

    // =============================================================================
    // Queue Integration
    // =============================================================================

    /**
     * @brief Sync queue state with external systems
     */
    void sync_queue_state();

    /**
     * @brief Handle queue events
     * @param event Queue event to handle
     */
    void handle_queue_event(const QueueEvent& event);

    // =============================================================================
    // Resource Integration
    // =============================================================================

    /**
     * @brief Update resource availability
     */
    void update_resource_availability();

    /**
     * @brief Predict resource requirements
     * @param jobs Jobs to analyze
     * @return Predicted resource requirements
     */
    std::map<ResourceType, double> predict_resource_requirements(const std::vector<PrintJob>& jobs);

    // =============================================================================
    // Event Handling
    // =============================================================================

    /**
     * @brief Set integration event callback
     */
    void set_event_callback(IntegrationEventCallback callback);

    /**
     * @brief Emit integration event
     */
    void emit_event(IntegrationEventType type, const std::string& source_system,
                   const std::string& job_id = "", const std::string& message = "",
                   const std::map<std::string, std::string>& data = {});

    // =============================================================================
    // Configuration and Monitoring
    // =============================================================================

    void update_config(const IntegrationConfig& config);
    IntegrationConfig get_config() const;

    struct IntegrationStats {
        size_t slicer_jobs_submitted = 0;
        size_t slicer_jobs_completed = 0;
        size_t slicer_jobs_failed = 0;
        size_t printer_jobs_sent = 0;
        size_t printer_jobs_completed = 0;
        size_t printer_jobs_failed = 0;
        double avg_slicing_time_seconds = 0.0;
        double avg_printing_time_seconds = 0.0;
        size_t events_processed = 0;
        std::chrono::system_clock::time_point last_activity;
    };

    IntegrationStats get_statistics() const;
    std::map<std::string, std::string> get_diagnostics() const;

    // =============================================================================
    // Advanced Features
    // =============================================================================

    /**
     * @begin Auto-scaling and load balancing
     */
    void enable_auto_scaling(bool enable);
    void optimize_resource_allocation();

    /**
     * @brief Failover and recovery
     */
    void enable_failover(bool enable);
    bool handle_printer_failure(const std::string& printer_id);
    bool handle_slicer_failure(const std::string& job_id);

    /**
     * @brief Performance monitoring
     */
    void start_performance_monitoring();
    void stop_performance_monitoring();
    std::map<std::string, double> get_performance_metrics() const;

private:
    PrintQueueIntegration() = default;
    ~PrintQueueIntegration();

    // Configuration
    IntegrationConfig config_;
    std::atomic<bool> running_{false};

    // Application references
    application::TurboSnailApp* slicer_app_ = nullptr;
    QueueManager* queue_manager_ = nullptr;
    ResourceManager* resource_manager_ = nullptr;

    // Integration components
    std::unique_ptr<ISlicerIntegration> slicer_integration_;
    std::unique_ptr<IPrinterIntegration> printer_integration_;

    // Event handling
    IntegrationEventCallback event_callback_;
    mutable std::mutex callback_mutex_;

    // Statistics
    IntegrationStats stats_;
    mutable std::mutex stats_mutex_;

    // Background threads
    std::thread sync_thread_;
    std::thread monitor_thread_;
    std::thread resource_thread_;
    std::atomic<bool> threads_running_{false};

    // Printer management
    std::map<std::string, std::chrono::system_clock::time_point> printer_health_;
    std::map<std::string, int> printer_job_counts_;
    mutable std::mutex printers_mutex_;

    // Failover
    std::vector<std::string> failover_printers_;
    std::map<std::string, std::chrono::system_clock::time_point> failed_printers_;

    // Private methods
    void sync_worker();
    void monitor_worker();
    void resource_worker();

    bool process_slicer_completion(const std::string& job_id, bool success);
    bool process_printer_completion(const std::string& printer_id, bool success);
    void handle_printer_health_check(const std::string& printer_id);
    void update_printer_loads();

    std::string select_optimal_printer(const PrintJob& job);
    bool can_handle_job(const std::string& printer_id, const PrintJob& job) const;
    double calculate_printer_score(const std::string& printer_id, const PrintJob& job) const;

    void update_statistics(const std::string& system, bool success);
    void emit_health_check_event(const std::string& printer_id, bool is_healthy);
    void handle_integration_error(const std::string& system, const std::string& error);
};

// =============================================================================
// Default Integration Implementations
// =============================================================================

/**
 * @brief Default slicer integration implementation
 */
class DefaultSlicerIntegration : public ISlicerIntegration {
public:
    DefaultSlicerIntegration(application::TurboSnailApp* slicer_app);
    ~DefaultSlicerIntegration() = default;

    bool slice_job(const std::string& job_id, const SlicingConfig& config) override;
    bool cancel_slicing(const std::string& job_id) override;
    bool get_slicing_status(const std::string& job_id, double& progress, std::string& status) override;
    std::string get_sliced_output_path(const std::string& job_id) override;

    bool validate_slicing_config(const SlicingConfig& config) override;
    std::vector<std::string> get_available_profiles() override;
    std::vector<std::string> get_available_materials() override;

    bool supports_async_slicing() const override;
    bool supports_multi_material() const override;
    bool supports_ai_optimization() const override;

private:
    application::TurboSnailApp* slicer_app_;
    std::map<std::string, std::chrono::system_clock::time_point> slicing_jobs_;
    mutable std::mutex jobs_mutex_;

    bool validate_job_files(const std::vector<JobFile>& files);
    std::string generate_output_path(const std::string& job_id);
};

/**
 * @brief Default printer integration implementation
 */
class DefaultPrinterIntegration : public IPrinterIntegration {
public:
    DefaultPrinterIntegration(output::PrinterConnectivity* connectivity);
    ~DefaultPrinterIntegration() = default;

    std::vector<std::string> get_available_printers() override;
    bool connect_printer(const std::string& printer_id) override;
    bool disconnect_printer(const std::string& printer_id) override;
    bool is_printer_connected(const std::string& printer_id) override;
    bool get_printer_status(const std::string& printer_id, std::map<std::string, std::string>& status) override;

    bool send_job_to_printer(const std::string& job_id, const std::string& printer_id,
                            const std::string& gcode_path) override;
    bool start_printing(const std::string& printer_id) override;
    bool pause_printing(const std::string& printer_id) override;
    bool resume_printing(const std::string& printer_id) override;
    bool cancel_printing(const std::string& printer_id) override;

    bool start_job_monitoring(const std::string& printer_id, const std::string& job_id) override;
    bool stop_job_monitoring(const std::string& printer_id) override;
    bool get_print_progress(const std::string& printer_id, double& progress,
                            std::string& status) override;

    bool supports_timelapse(const std::string& printer_id) const override;
    bool supports_camera(const std::string& printer_id) const override;
    bool supports_remote_control(const std::string& printer_id) const override;

private:
    output::PrinterConnectivity* connectivity_;
    std::map<std::string, std::string> printer_job_ids_;
    mutable std::mutex printers_mutex_;

    bool validate_gcode_file(const std::string& gcode_path);
    std::string get_printer_connection_string(const std::string& printer_id);
};

// =============================================================================
// Integration Utilities
// =============================================================================

/**
 * @brief Event bridge for connecting different systems
 */
class EventBridge {
public:
    static void bridge_queue_to_integration(QueueManager& queue_manager,
                                           PrintQueueIntegration& integration);
    static void bridge_integration_to_queue(PrintQueueIntegration& integration,
                                           QueueManager& queue_manager);
    static void bridge_printer_to_integration(output::PrinterConnectivity& connectivity,
                                           PrintQueueIntegration& integration);
};

/**
 * @brief Integration health monitor
 */
class IntegrationHealthMonitor {
public:
    static bool check_slicer_health(ISlicerIntegration& slicer);
    static bool check_printer_health(IPrinterIntegration& printer);
    static bool check_queue_health(QueueManager& queue_manager);
    static bool check_resource_health(ResourceManager& resource_manager);
    static std::map<std::string, bool> check_all_systems_health();
};

} // namespace print_queue
} // namespace turbo_snail