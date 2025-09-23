/**
 * @file print_queue_system.hpp
 * @brief Main print queue system integration header
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

// Core components
#include "print_queue_types.hpp"
#include "print_job_impl.hpp"
#include "queue_manager.hpp"
#include "queue_manager_impl.hpp"
#include "job_scheduler_executor.hpp"
#include "resource_manager.hpp"
#include "queue_persistence.hpp"
#include "notification_system.hpp"
#include "integration_layer.hpp"

// UI components
#include "../../ui/imgui/print_queue_ui.hpp"

// Standard library includes
#include <memory>
#include <string>
#include <vector>
#include <functional>

namespace turbo_snail {
namespace print_queue {

// =============================================================================
// Main Print Queue System Class
// =============================================================================

/**
 * @brief Main print queue management system
 *
 * This is the primary interface for the entire print queue system.
 * It provides a simple, unified API for all print queue operations.
 *
 * Features:
 * - Complete job lifecycle management
 * - Priority scheduling and resource management
 * - Multi-printer support and load balancing
 * - Comprehensive monitoring and notifications
 * - Persistent storage and recovery
 * - Full GUI integration
 * - Enterprise-grade reliability and scalability
 */
class PrintQueueSystem {
public:
    static PrintQueueSystem& instance();

    // =============================================================================
    // System Lifecycle
    // =============================================================================

    /**
     * @brief Initialize the complete print queue system
     * @param config_path Optional configuration file path
     * @return True if initialization successful
     */
    bool initialize(const std::string& config_path = "");

    /**
     * @brief Shutdown the print queue system
     */
    void shutdown();

    /**
     * @brief Check if system is running
     */
    bool is_running() const;

    // =============================================================================
    // Job Management (Simple API)
    // =============================================================================

    /**
     * @brief Add a new print job to the queue
     * @param name Job name
     * @param file_path Path to 3D model file
     * @param material Material type
     * @param priority Job priority
     * @return Job ID if successful, empty string if failed
     */
    std::string add_print_job(const std::string& name,
                             const std::string& file_path,
                             const std::string& material = "PLA Standard",
                             JobPriority priority = JobPriority::NORMAL);

    /**
     * @brief Add a batch of print jobs
     * @param jobs List of jobs to add
     * @return Number of jobs successfully added
     */
    size_t add_batch_jobs(const std::vector<std::pair<std::string, std::string>>& jobs);  // name, file_path pairs

    /**
     * @brief Cancel a print job
     * @param job_id Job ID to cancel
     * @param reason Cancellation reason
     * @return True if cancelled successfully
     */
    bool cancel_job(const std::string& job_id, const std::string& reason = "");

    /**
     * @brief Pause a running job
     * @param job_id Job ID to pause
     * @return True if paused successfully
     */
    bool pause_job(const std::string& job_id);

    /**
     * @brief Resume a paused job
     * @param job_id Job ID to resume
     * @return True if resumed successfully
     */
    bool resume_job(const std::string& job_id);

    /**
     * @brief Get job status and information
     * @param job_id Job ID
     * @return Job information (empty if not found)
     */
    PrintJob get_job_info(const std::string& job_id) const;

    /**
     * @brief Get all jobs in the queue
     * @return List of all jobs
     */
    std::vector<PrintJob> get_all_jobs() const;

    // =============================================================================
    // Queue Management (Simple API)
    // =============================================================================

    /**
     * @brief Start/pause the entire queue
     */
    void start_queue();
    void pause_queue();

    /**
     * @brief Clear all jobs from the queue
     * @param preserve_history Keep job history
     * @return Number of jobs cleared
     */
    size_t clear_queue(bool preserve_history = true);

    /**
     * @brief Get queue statistics
     */
    QueueStatistics get_queue_statistics() const;

    /**
     * @brief Get estimated wait time for new jobs
     */
    std::chrono::seconds get_estimated_wait_time() const;

    // =============================================================================
    // Printer Management (Simple API)
    // =============================================================================

    /**
     * @brief Get list of available printers
     */
    std::vector<std::string> get_available_printers() const;

    /**
     * @brief Assign job to specific printer
     * @param job_id Job ID
     * @param printer_id Printer ID
     * @return True if assigned successfully
     */
    bool assign_to_printer(const std::string& job_id, const std::string& printer_id);

    /**
     * @brief Get printer status and load
     * @param printer_id Printer ID
     * @return Printer status information
     */
    std::map<std::string, std::string> get_printer_status(const std::string& printer_id) const;

    // =============================================================================
    // GUI Integration
    // =============================================================================

    /**
     * @brief Get the print queue UI component
     */
    ui::PrintQueueUI* get_ui_component();

    /**
     * @brief Render the print queue interface
     * @param available_size Available size for rendering
     */
    void render_ui(const ImVec2& available_size);

    /**
     * @brief Handle GUI events
     * @param event GUI event to handle
     */
    void handle_ui_event(const ui::QueueUIEvent& event);

    // =============================================================================
    // Advanced Features (Expert API)
    // =============================================================================

    /**
     * @brief Get access to underlying queue manager
     */
    QueueManager* get_queue_manager();

    /**
     * @brief Get access to resource manager
     */
    ResourceManager* get_resource_manager();

    /**
     * @brief Get access to notification system
     */
    NotificationSystem* get_notification_system();

    /**
     * @brief Get access to integration layer
     */
    PrintQueueIntegration* get_integration_layer();

    /**
     * @brief Import/export queue state
     */
    std::string export_queue_state() const;
    bool import_queue_state(const std::string& state);

    // =============================================================================
    // Configuration and Diagnostics
    // =============================================================================

    /**
     * @brief Load configuration from file
     * @param config_path Configuration file path
     * @return True if loaded successfully
     */
    bool load_configuration(const std::string& config_path);

    /**
     * @brief Save configuration to file
     * @param config_path Configuration file path
     * @return True if saved successfully
     */
    bool save_configuration(const std::string& config_path) const;

    /**
     * @brief Get system diagnostics
     */
    std::map<std::string, std::string> get_diagnostics() const;

    /**
     * @brief Get comprehensive system status
     */
    struct SystemStatus {
        bool queue_running = false;
        bool ui_initialized = false;
        bool printers_available = false;
        bool notifications_enabled = false;
        size_t total_jobs = 0;
        size_t active_jobs = 0;
        double system_load_percent = 0.0;
        std::string last_error;
        std::chrono::system_clock::time_point last_activity;
    };

    SystemStatus get_system_status() const;

private:
    PrintQueueSystem() = default;
    ~PrintQueueSystem();

    // Core components
    std::unique_ptr<QueueManager> queue_manager_;
    std::unique_ptr<ResourceManager> resource_manager_;
    std::unique_ptr<NotificationSystem> notification_system_;
    std::unique_ptr<PrintQueueIntegration> integration_layer_;
    std::unique_ptr<ui::PrintQueueUI> ui_component_;

    // System state
    std::atomic<bool> initialized_{false};
    std::atomic<bool> running_{false};

    // Configuration
    std::string config_path_;
    std::chrono::system_clock::time_point last_config_load_;

    // Event handling
    void setup_event_handlers();
    void handle_queue_event(const QueueEvent& event);
    void handle_integration_event(const IntegrationEvent& event);
    void handle_ui_event_internal(const ui::QueueUIEvent& event);

    // Utility methods
    bool initialize_components();
    bool initialize_ui();
    void shutdown_components();
    void validate_system_state();
    void log_system_event(const std::string& event, const std::string& details = "");
};

// =============================================================================
// Quick Start Examples
// =============================================================================

/**
 * @brief Quick start examples and usage patterns
 */
class PrintQueueExamples {
public:
    /**
     * @brief Basic usage example
     */
    static void basic_usage_example();

    /**
     * @brief Batch processing example
     */
    static void batch_processing_example();

    /**
     * @brief Advanced scheduling example
     */
    static void advanced_scheduling_example();

    /**
     * @brief Resource management example
     */
    static void resource_management_example();

    /**
     * @brief Notifications example
     */
    static void notifications_example();

    /**
     * @brief Integration example
     */
    static void integration_example();
};

// =============================================================================
// System Configuration
// =============================================================================

/**
 * @brief Complete system configuration
 */
struct PrintQueueSystemConfig {
    // Queue configuration
    QueueConfig queue_config;

    // Resource configuration
    ResourceConfig resource_config;

    // Persistence configuration
    PersistenceConfig persistence_config;

    // Integration configuration
    IntegrationConfig integration_config;

    // Notification configuration
    NotificationConfig notification_config;

    // UI configuration
    ui::PrintQueueUIConfig ui_config;

    // System settings
    bool enable_auto_start = true;
    bool enable_diagnostics = true;
    bool enable_logging = true;
    std::string log_level = "INFO";
    std::string log_file = "print_queue.log";

    // Validation
    bool validate() const;
    static PrintQueueSystemConfig load_from_file(const std::string& config_path);
    bool save_to_file(const std::string& config_path) const;
};

// =============================================================================
// Convenience Functions
// =============================================================================

/**
 * @brief Initialize print queue system with default settings
 */
bool initialize_print_queue_system();

/**
 * @brief Create and queue a simple print job
 */
std::string queue_simple_print(const std::string& name, const std::string& file_path);

/**
 * @brief Get current queue status as human-readable string
 */
std::string get_queue_status_string();

/**
 * @brief Check if system is healthy and ready for use
 */
bool is_print_queue_system_healthy();

} // namespace print_queue
} // namespace turbo_snail

// =============================================================================
// Global Convenience Macros
// =============================================================================

#define TURBOSNAIL_QUEUE() turbo_snail::print_queue::PrintQueueSystem::instance()
#define TURBOSNAIL_QUEUE_ADD_JOB(name, file_path) \
    TURBOSNAIL_QUEUE().add_print_job(name, file_path)
#define TURBOSNAIL_QUEUE_GET_STATS() \
    TURBOSNAIL_QUEUE().get_queue_statistics()
#define TURBOSNAIL_QUEUE_RENDER_UI(size) \
    TURBOSNAIL_QUEUE().render_ui(size)

// =============================================================================
// Version Information
// =============================================================================

#define TURBOSNAIL_PRINT_QUEUE_VERSION_MAJOR 1
#define TURBOSNAIL_PRINT_QUEUE_VERSION_MINOR 0
#define TURBOSNAIL_PRINT_QUEUE_VERSION_PATCH 0

#define TURBOSNAIL_PRINT_QUEUE_VERSION_STRING \
    "1.0.0"

#define TURBOSNAIL_PRINT_QUEUE_VERSION \
    ((TURBOSNAIL_PRINT_QUEUE_VERSION_MAJOR << 16) | \
     (TURBOSNAIL_PRINT_QUEUE_VERSION_MINOR << 8) | \
     (TURBOSNAIL_PRINT_QUEUE_VERSION_PATCH))