/**
 * @file queue_persistence.hpp
 * @brief QueuePersistence system for recovery and backup
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include "print_queue_types.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace print_queue {

// =============================================================================
// Persistence Configuration
// =============================================================================

/**
 * @brief Persistence configuration
 */
struct PersistenceConfig {
    // Storage settings
    std::string storage_directory = "./queue_data";
    std::string backup_directory = "./queue_backups";
    std::string queue_state_file = "queue_state.json";
    std::string job_history_file = "job_history.json";
    std::string statistics_file = "queue_statistics.json";

    // Backup settings
    bool enable_auto_backup = true;
    std::chrono::hours backup_interval{24};  // Daily backups
    int max_backup_files = 30;               // Keep 30 days of backups
    bool compress_backups = true;

    // Persistence strategy
    enum class Strategy {
        MEMORY_ONLY,     // No persistence
        FILE_BASED,      // File-based persistence
        DATABASE,        // Database persistence
        HYBRID          // Hybrid approach
    };

    Strategy strategy = Strategy::FILE_BASED;

    // Write frequency
    enum class WriteFrequency {
        IMMEDIATE,      // Write immediately on change
        PERIODIC,       // Write periodically
        ON_SHUTDOWN     // Write only on shutdown
    };

    WriteFrequency write_frequency = WriteFrequency::PERIODIC;
    std::chrono::seconds write_interval{300};  // Write every 5 minutes

    // Recovery settings
    bool enable_auto_recovery = true;
    bool validate_on_load = true;
    bool create_backup_before_load = true;
    int max_recovery_attempts = 3;

    // Performance
    bool enable_async_writes = true;
    size_t max_memory_cache = 1000;  // Max jobs to cache in memory
    bool enable_compression = true;
};

// =============================================================================
// Persistence Event Types
// =============================================================================

/**
 * @brief Persistence event types
 */
enum class PersistenceEventType {
    SAVE_STARTED,
    SAVE_COMPLETED,
    SAVE_FAILED,
    LOAD_STARTED,
    LOAD_COMPLETED,
    LOAD_FAILED,
    BACKUP_CREATED,
    BACKUP_FAILED,
    RECOVERY_STARTED,
    RECOVERY_COMPLETED,
    RECOVERY_FAILED,
    VALIDATION_FAILED,
    CORRUPTION_DETECTED
};

// =============================================================================
// Persistence Event Data
// =============================================================================

/**
 * @brief Persistence event information
 */
struct PersistenceEvent {
    PersistenceEventType type;
    std::string message;
    std::chrono::system_clock::time_point timestamp;
    std::string file_path;
    size_t file_size_bytes = 0;
    std::string error_details;
    std::map<std::string, std::string> metadata;
};

// =============================================================================
// Queue Persistence Class
// =============================================================================

/**
 * @brief Queue persistence and recovery system
 *
 * Features:
 * - Multiple persistence strategies (file, database, hybrid)
 * - Automatic backup and recovery
 * - Data validation and corruption detection
 * - Async writes for performance
 * - Compression and encryption support
 * - Comprehensive error handling
 */
class QueuePersistence {
public:
    using PersistenceCallback = std::function<void(const PersistenceEvent&)>;

    // =============================================================================
    // Lifecycle Management
    // =============================================================================

    QueuePersistence();
    ~QueuePersistence();

    /**
     * @brief Initialize persistence system
     * @param config Configuration settings
     * @return True if initialization successful
     */
    bool initialize(const PersistenceConfig& config = PersistenceConfig());

    /**
     * @brief Shutdown persistence system
     */
    void shutdown();

    /**
     * @brief Check if persistence is running
     */
    bool is_running() const;

    // =============================================================================
    // Queue State Management
    // =============================================================================

    /**
     * @brief Save complete queue state
     * @param jobs Map of all jobs
     * @param stats Queue statistics
     * @return True if save successful
     */
    bool save_queue_state(const PrintJobMap& jobs, const QueueStatistics& stats);

    /**
     * @brief Load complete queue state
     * @param jobs Output parameter for loaded jobs
     * @param stats Output parameter for loaded statistics
     * @return True if load successful
     */
    bool load_queue_state(PrintJobMap& jobs, QueueStatistics& stats);

    /**
     * @brief Save individual job
     * @param job Job to save
     * @return True if save successful
     */
    bool save_job(const PrintJob& job);

    /**
     * @brief Load individual job
     * @param job_id Job ID to load
     * @return Loaded job (empty if not found)
     */
    PrintJob load_job(const std::string& job_id);

    /**
     * @brief Delete job from persistent storage
     * @param job_id Job ID to delete
     * @return True if deletion successful
     */
    bool delete_job(const std::string& job_id);

    // =============================================================================
    // Backup and Recovery
    // =============================================================================

    /**
     * @brief Create backup of current queue state
     * @param description Optional backup description
     * @return Backup file path (empty if failed)
     */
    std::string create_backup(const std::string& description = "");

    /**
     * @brief Restore queue from backup
     * @param backup_path Path to backup file
     * @param jobs Output parameter for restored jobs
     * @param stats Output parameter for restored statistics
     * @return True if restore successful
     */
    bool restore_from_backup(const std::string& backup_path,
                            PrintJobMap& jobs, QueueStatistics& stats);

    /**
     * @brief List available backups
     * @return List of backup file paths with timestamps
     */
    std::vector<std::pair<std::string, std::chrono::system_clock::time_point>> list_backups() const;

    /**
     * @brief Delete old backups
     * @param keep_count Number of backups to keep
     * @return Number of backups deleted
     */
    size_t cleanup_old_backups(int keep_count = 30);

    // =============================================================================
    // Data Integrity
    // =============================================================================

    /**
     * @brief Validate queue data integrity
     * @param jobs Jobs to validate
     * @param stats Statistics to validate
     * @return True if data is valid
     */
    bool validate_data_integrity(const PrintJobMap& jobs, const QueueStatistics& stats) const;

    /**
     * @brief Check for data corruption
     * @return True if corruption detected
     */
    bool check_corruption() const;

    /**
     * @brief Repair corrupted data
     * @return True if repair was successful
     */
    bool repair_corrupted_data();

    // =============================================================================
    // Configuration and Monitoring
    // =============================================================================

    /**
     * @brief Update persistence configuration
     * @param config New configuration
     */
    void update_config(const PersistenceConfig& config);

    /**
     * @brief Get current configuration
     */
    PersistenceConfig get_config() const;

    /**
     * @brief Set persistence event callback
     */
    void set_event_callback(PersistenceCallback callback);

    /**
     * @brief Get persistence statistics
     */
    struct PersistenceStats {
        size_t total_saves = 0;
        size_t total_loads = 0;
        size_t failed_saves = 0;
        size_t failed_loads = 0;
        size_t total_backups = 0;
        double avg_save_time_ms = 0.0;
        double avg_load_time_ms = 0.0;
        size_t current_storage_size_bytes = 0;
        std::chrono::system_clock::time_point last_save;
        std::chrono::system_clock::time_point last_load;
        std::chrono::system_clock::time_point last_backup;
    };

    PersistenceStats get_statistics() const;

    /**
     * @brief Get diagnostics information
     */
    std::map<std::string, std::string> get_diagnostics() const;

    // =============================================================================
    // Advanced Features
    // =============================================================================

    /**
     * @brief Export queue data to external format
     * @param format Export format ("json", "csv", "xml")
     * @param output_path Output file path
     * @return True if export successful
     */
    bool export_data(const std::string& format, const std::string& output_path) const;

    /**
     * @brief Import queue data from external format
     * @param format Import format ("json", "csv", "xml")
     * @param input_path Input file path
     * @param jobs Output parameter for imported jobs
     * @return True if import successful
     */
    bool import_data(const std::string& format, const std::string& input_path,
                     PrintJobMap& jobs);

    /**
     * @brief Get storage usage information
     */
    std::map<std::string, size_t> get_storage_usage() const;

    /**
     * @brief Compress old data to save space
     * @param older_than Age threshold for compression
     * @return Number of files compressed
     */
    size_t compress_old_data(const std::chrono::days& older_than);

private:
    // Configuration
    PersistenceConfig config_;
    std::atomic<bool> running_{false};

    // Event callback
    PersistenceCallback event_callback_;
    mutable std::mutex callback_mutex_;

    // Statistics
    PersistenceStats stats_;
    mutable std::mutex stats_mutex_;

    // Background thread for periodic writes
    std::thread write_thread_;
    std::atomic<bool> write_thread_running_{false};
    std::condition_variable write_condition_;
    std::mutex write_mutex_;

    // Pending write data
    struct PendingWrite {
        PrintJobMap jobs;
        QueueStatistics stats;
        std::chrono::system_clock::time_point timestamp;
    };

    std::unique_ptr<PendingWrite> pending_write_;

    // Private methods
    void write_worker();
    bool save_queue_state_impl(const PrintJobMap& jobs, const QueueStatistics& stats);
    bool load_queue_state_impl(PrintJobMap& jobs, QueueStatistics& stats);
    bool save_job_impl(const PrintJob& job);
    PrintJob load_job_impl(const std::string& job_id);
    bool delete_job_impl(const std::string& job_id);

    // File operations
    std::string get_queue_state_path() const;
    std::string get_job_history_path() const;
    std::string get_statistics_path() const;
    std::string generate_backup_path(const std::string& description = "") const;
    bool ensure_directory_exists(const std::string& path) const;

    // Data validation
    bool validate_job_json(const nlohmann::json& job_json) const;
    bool validate_stats_json(const nlohmann::json& stats_json) const;
    bool validate_file_integrity(const std::string& file_path) const;

    // Compression and encryption
    bool compress_file(const std::string& input_path, const std::string& output_path) const;
    bool decompress_file(const std::string& input_path, const std::string& output_path) const;
    std::string calculate_file_hash(const std::string& file_path) const;

    // Helper methods
    void emit_event(PersistenceEventType type, const std::string& message = "",
                   const std::string& file_path = "", const std::string& error = "");
    void update_statistics(bool is_save, bool success, std::chrono::milliseconds duration);
    void start_periodic_writes();
    void stop_periodic_writes();
    void cleanup_temp_files();
};

// =============================================================================
// Data Recovery Strategies
// =============================================================================

/**
 * @brief Recovery strategy interface
 */
class IRecoveryStrategy {
public:
    virtual ~IRecoveryStrategy() = default;

    /**
     * @brief Attempt to recover corrupted data
     * @param corrupted_path Path to corrupted file
     * @param backup_path Path to backup file (if available)
     * @param recovered_path Output path for recovered data
     * @return True if recovery successful
     */
    virtual bool recover(const std::string& corrupted_path,
                        const std::string& backup_path,
                        const std::string& recovered_path) = 0;

    /**
     * @brief Check if strategy can handle the corruption
     * @param corruption_type Type of corruption detected
     * @return True if strategy can handle it
     */
    virtual bool can_handle(const std::string& corruption_type) const = 0;
};

/**
 * @brief JSON recovery strategy
 */
class JsonRecoveryStrategy : public IRecoveryStrategy {
public:
    bool recover(const std::string& corrupted_path,
                const std::string& backup_path,
                const std::string& recovered_path) override;

    bool can_handle(const std::string& corruption_type) const override;

private:
    bool attempt_json_repair(const std::string& input_path, const std::string& output_path);
    bool attempt_partial_recovery(const std::string& input_path, const std::string& output_path);
};

// =============================================================================
// Persistence Utilities
// =============================================================================

/**
 * @brief Data migration tools
 */
class DataMigration {
public:
    /**
     * @brief Migrate data from old format to new format
     * @param old_format_path Path to old format data
     * @param new_format_path Path for new format data
     * @return True if migration successful
     */
    static bool migrate_format(const std::string& old_format_path,
                              const std::string& new_format_path);

    /**
     * @brief Upgrade data schema
     * @param data_path Path to data file
     * @param target_version Target schema version
     * @return True if upgrade successful
     */
    static bool upgrade_schema(const std::string& data_path, int target_version);

    /**
     * @brief Detect data format version
     * @param data_path Path to data file
     * @return Detected version (-1 if unknown)
     */
    static int detect_version(const std::string& data_path);
};

/**
 * @brief Performance optimization utilities
 */
class PersistenceOptimizer {
public:
    /**
     * @brief Optimize storage layout
     * @param persistence_system Reference to persistence system
     * @return True if optimization successful
     */
    static bool optimize_storage_layout(QueuePersistence& persistence_system);

    /**
     * @brief Defragment storage files
     * @param persistence_system Reference to persistence system
     * @return True if defragmentation successful
     */
    static bool defragment_storage(QueuePersistence& persistence_system);

    /**
     * @brief Analyze storage performance
     * @param persistence_system Reference to persistence system
     * @return Performance analysis report
     */
    static std::map<std::string, std::string> analyze_performance(QueuePersistence& persistence_system);
};

} // namespace print_queue
} // namespace turbo_snail