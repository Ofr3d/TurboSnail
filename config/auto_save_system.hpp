/**
 * @file auto_save_system.hpp
 * @brief Auto-save system for configuration settings
 */

#ifndef AUTO_SAVE_SYSTEM_HPP
#define AUTO_SAVE_SYSTEM_HPP

#include "config_types.hpp"
#include "settings_file_manager.hpp"
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <functional>

namespace turbo_snail {
namespace config {

/**
 * @brief Auto-save trigger events
 */
enum class AutoSaveTrigger {
    TIMER,           // Time-based auto-save
    ON_CHANGE,       // Save when settings change
    ON_EXIT,         // Save on application exit
    ON_IDLE,         // Save when application is idle
    MANUAL,          // Manual trigger
    CRASH_RECOVERY,  // Save for crash recovery
    LOW_MEMORY,      // Save when memory is low
    USER_ACTION      // Save after specific user actions
};

/**
 * @brief Auto-save configuration
 */
struct AutoSaveConfig {
    bool enabled;
    std::chrono::seconds interval;
    std::vector<AutoSaveTrigger> triggers;
    int max_backup_count;
    std::chrono::seconds minimum_change_interval;
    bool save_only_changed_settings;
    bool compress_backups;
    bool validate_before_save;
    bool notify_on_save;
    std::filesystem::path save_directory;
    std::string file_prefix;

    AutoSaveConfig() : enabled(true), interval(std::chrono::seconds(300)), // 5 minutes
                      max_backup_count(10), minimum_change_interval(std::chrono::seconds(30)),
                      save_only_changed_settings(true), compress_backups(false),
                      validate_before_save(true), notify_on_save(false),
                      file_prefix("autosave_") {}
};

/**
 * @brief Auto-save event information
 */
struct AutoSaveEvent {
    AutoSaveTrigger trigger;
    std::chrono::system_clock::time_point timestamp;
    std::string description;
    bool successful;
    std::string error_message;
    size_t bytes_saved;
    std::filesystem::path file_path;

    AutoSaveEvent() : trigger(AutoSaveTrigger::MANUAL), successful(false), bytes_saved(0) {}
};

/**
 * @brief Auto-save statistics
 */
struct AutoSaveStats {
    size_t total_saves;
    size_t successful_saves;
    size_t failed_saves;
    size_t timer_triggered_saves;
    size_t change_triggered_saves;
    std::chrono::system_clock::time_point last_save_time;
    std::chrono::system_clock::time_point last_successful_save_time;
    std::chrono::system_clock::time_point last_failed_save_time;
    double average_save_time_ms;
    std::string last_error_message;
    std::unordered_map<AutoSaveTrigger, size_t> trigger_counts;

    AutoSaveStats() : total_saves(0), successful_saves(0), failed_saves(0),
                     timer_triggered_saves(0), change_triggered_saves(0),
                     average_save_time_ms(0.0) {}
};

/**
 * @brief Auto-save callback function type
 */
using AutoSaveCallback = std::function<void(const AutoSaveEvent& event)>;

/**
 * @brief Auto-save system for timed and event-driven configuration persistence
 */
class AutoSaveSystem {
public:
    AutoSaveSystem();
    ~AutoSaveSystem();

    // Configuration management
    void configure(const AutoSaveConfig& config);
    AutoSaveConfig get_configuration() const;
    void enable(bool enable);
    bool is_enabled() const;
    void set_interval(std::chrono::seconds interval);
    std::chrono::seconds get_interval() const;

    // Trigger management
    void add_trigger(AutoSaveTrigger trigger);
    void remove_trigger(AutoSaveTrigger trigger);
    bool has_trigger(AutoSaveTrigger trigger) const;
    std::vector<AutoSaveTrigger> get_active_triggers() const;

    // Auto-save operations
    bool trigger_auto_save(AutoSaveTrigger trigger = AutoSaveTrigger::MANUAL);
    bool trigger_immediate_save();
    void request_save_on_idle();
    void schedule_save_after(std::chrono::seconds delay);

    // Settings data management
    void update_settings(const std::unordered_map<std::string, ConfigValue>& settings);
    void update_setting(const std::string& key, const ConfigValue& value);
    void mark_settings_changed();
    bool has_settings_changed() const;
    void clear_changed_flag();

    // Callback management
    void register_callback(AutoSaveCallback callback);
    void unregister_callback(AutoSaveCallback callback);
    void clear_callbacks();

    // Event management
    std::vector<AutoSaveEvent> get_save_history(size_t limit = 100) const;
    AutoSaveEvent get_last_save_event() const;
    void clear_save_history();

    // Statistics and monitoring
    AutoSaveStats get_statistics() const;
    void reset_statistics();
    double get_success_rate() const;
    std::chrono::system_clock::time_point get_next_scheduled_save() const;

    // Backup management
    std::vector<std::filesystem::path> get_auto_save_backups() const;
    bool restore_from_auto_save(const std::filesystem::path& backup_path);
    bool cleanup_old_backups(size_t keep_count = 0);
    bool prune_corrupted_backups();

    // Recovery and safety
    bool has_crash_recovery_backup() const;
    bool restore_from_crash_recovery();
    void create_crash_recovery_backup();

    // Performance optimization
    void enable_compression(bool enable);
    void set_maximum_file_size(size_t max_size_bytes);
    void optimize_backup_storage();
    size_t get_total_backup_size() const;

    // Integration hooks
    void on_application_start();
    void on_application_exit();
    void on_settings_changed(const std::string& key);
    void on_idle_state_entered();
    void on_low_memory_warning();
    void on_before_critical_operation();

    // Testing and debugging
    void force_save_now();
    void simulate_crash();
    std::string get_diagnostic_info() const;
    bool validate_backup_integrity() const;

private:
    // Configuration
    AutoSaveConfig config_;
    mutable std::mutex config_mutex_;

    // Settings data
    std::unordered_map<std::string, ConfigValue> current_settings_;
    std::unordered_map<std::string, ConfigValue> last_saved_settings_;
    mutable std::mutex settings_mutex_;

    // Auto-save thread
    std::thread auto_save_thread_;
    std::atomic<bool> auto_save_running_;
    std::condition_variable auto_save_condition_;
    mutable std::mutex thread_mutex_;

    // Event handling
    std::vector<AutoSaveEvent> save_history_;
    mutable std::mutex history_mutex_;

    // Statistics
    AutoSaveStats statistics_;
    mutable std::mutex stats_mutex_;

    // Callbacks
    std::vector<AutoSaveCallback> callbacks_;
    mutable std::mutex callback_mutex_;

    // State tracking
    std::atomic<bool> settings_changed_;
    std::atomic<bool> save_requested_;
    std::atomic<bool> idle_save_requested_;
    std::chrono::system_clock::time_point last_save_time_;
    std::chrono::system_clock::time_point last_change_time_;
    std::chrono::system_clock::time_point next_scheduled_save_;

    // File management
    std::unique_ptr<SettingsFileManager> file_manager_;
    std::filesystem::path auto_save_directory_;
    std::string current_session_id_;

    // Internal methods
    void auto_save_worker();
    void start_auto_save_thread();
    void stop_auto_save_thread();

    // Save operations
    bool perform_auto_save(AutoSaveTrigger trigger);
    bool save_settings_to_file(const std::filesystem::path& file_path);
    std::filesystem::path generate_auto_save_path() const;
    std::string generate_session_id() const;

    // Trigger handling
    void handle_timer_trigger();
    void handle_change_trigger();
    void handle_idle_trigger();
    void handle_exit_trigger();

    // Backup management
    std::filesystem::path get_crash_recovery_path() const;
    std::vector<std::filesystem::path> find_auto_save_files() const;
    bool is_auto_save_file(const std::filesystem::path& file_path) const;
    std::chrono::system_clock::time_point get_file_timestamp(const std::filesystem::path& file_path) const;

    // Validation and recovery
    bool validate_auto_save_file(const std::filesystem::path& file_path) const;
    bool repair_auto_save_file(const std::filesystem::path& file_path);
    std::unordered_map<std::string, ConfigValue> load_auto_save_file(const std::filesystem::path& file_path) const;

    // Utility methods
    void notify_callbacks(const AutoSaveEvent& event);
    void update_statistics(const AutoSaveEvent& event);
    void add_to_history(const AutoSaveEvent& event);
    std::string trigger_to_string(AutoSaveTrigger trigger) const;
    bool should_save_now() const;
    bool is_save_needed() const;
    std::chrono::system_clock::time_point calculate_next_save_time() const;

    // Cleanup
    void cleanup_resources();
    void ensure_directory_exists();
    void remove_old_files(const std::filesystem::path& directory, size_t keep_count);
};

/**
 * @brief Auto-save utility functions
 */
namespace auto_save_utils {
    // Time utilities
    std::chrono::system_clock::time_point get_next_save_time(std::chrono::seconds interval);
    std::string format_timestamp(std::chrono::system_clock::time_point timestamp);
    std::chrono::seconds parse_interval(const std::string& interval_str);

    // File utilities
    std::filesystem::path get_default_auto_save_directory();
    std::vector<std::filesystem::path> find_orphaned_auto_save_files();
    bool is_valid_auto_save_file(const std::filesystem::path& file_path);
    size_t calculate_directory_size(const std::filesystem::path& directory);

    // Configuration utilities
    AutoSaveConfig create_default_config();
    AutoSaveConfig create_aggressive_config();
    AutoSaveConfig create_conservative_config();
    AutoSaveConfig create_debug_config();

    // Recovery utilities
    bool attempt_crash_recovery();
    std::vector<std::filesystem::path> find_crash_recovery_files();
    bool create_recovery_report(const std::filesystem::path& report_path);

    // Performance utilities
    void optimize_auto_save_performance();
    void monitor_auto_save_performance();
    std::string generate_performance_report();
}

} // namespace config
} // namespace turbo_snail

#endif // AUTO_SAVE_SYSTEM_HPP