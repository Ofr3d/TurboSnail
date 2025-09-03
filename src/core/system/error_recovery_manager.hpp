#ifndef MAKO_ERROR_RECOVERY_MANAGER_HPP
#define MAKO_ERROR_RECOVERY_MANAGER_HPP

#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <chrono>
#include <unordered_map>

namespace mako::core::system {

/**
 * @brief Production-grade error recovery and resilience management system
 * 
 * This system provides:
 * - Graceful degradation for unsupported features
 * - Automatic fallback quality modes
 * - Memory exhaustion recovery
 * - Corrupted file handling with repair attempts
 * - Crash recovery and auto-save states
 * - Performance monitoring and adaptive optimization
 */
class ErrorRecoveryManager {
public:
    enum class ErrorSeverity {
        WARNING,     // Non-critical, can continue with degraded performance
        RECOVERABLE, // Serious but recoverable, fallback mode activated
        CRITICAL,    // System stability at risk, emergency recovery needed
        FATAL        // Unrecoverable, graceful shutdown required
    };

    enum class RecoveryStrategy {
        IGNORE,           // Continue normal operation
        DEGRADE_QUALITY,  // Reduce quality settings to continue
        FALLBACK_MODE,    // Switch to simpler algorithms
        EMERGENCY_SAVE,   // Save current state and attempt recovery
        GRACEFUL_EXIT     // Clean shutdown with state preservation
    };

    struct ErrorContext {
        std::string error_code;
        std::string error_message;
        std::string component;
        ErrorSeverity severity;
        std::chrono::system_clock::time_point timestamp;
        size_t memory_usage_mb;
        std::string current_operation;
        std::unordered_map<std::string, std::string> additional_data;
    };

    struct RecoveryAction {
        RecoveryStrategy strategy;
        std::function<bool()> recovery_function;
        std::string description;
        int priority; // Lower numbers = higher priority
    };

    struct SystemState {
        bool is_stable = true;
        size_t total_errors = 0;
        size_t critical_errors = 0;
        std::chrono::system_clock::time_point last_error;
        size_t memory_pressure_level = 0; // 0-10 scale
        double cpu_usage_percent = 0.0;
        bool fallback_mode_active = false;
        std::string current_fallback_reason;
    };

    static ErrorRecoveryManager& instance();

    // Core error handling
    bool handle_error(const ErrorContext& context);
    void register_recovery_action(const std::string& error_code, const RecoveryAction& action);
    void clear_recovery_actions(const std::string& error_code);

    // Memory management integration
    void report_memory_pressure(size_t current_mb, size_t peak_mb, size_t available_mb);
    bool is_memory_pressure_critical() const;
    void trigger_memory_cleanup();

    // State management
    SystemState get_system_state() const;
    void save_recovery_checkpoint(const std::string& operation, const std::string& state_data);
    std::string load_last_checkpoint();
    void clear_checkpoints();

    // Quality degradation management
    void enable_fallback_mode(const std::string& reason);
    void disable_fallback_mode();
    bool is_fallback_mode_active() const;
    std::string get_fallback_reason() const;

    // Performance monitoring
    void start_performance_monitor(const std::string& operation);
    void end_performance_monitor(const std::string& operation);
    double get_average_performance(const std::string& operation) const;

    // File corruption handling
    struct FileRepairResult {
        bool repair_successful = false;
        std::string repair_method_used;
        size_t triangles_recovered = 0;
        size_t triangles_discarded = 0;
        std::vector<std::string> warnings;
    };

    FileRepairResult attempt_file_repair(const std::string& file_path);
    bool validate_mesh_integrity(const std::string& file_path);

    // Configuration
    void set_max_memory_usage_mb(size_t max_mb);
    void set_error_threshold(ErrorSeverity severity, size_t max_count_per_hour);
    void enable_auto_recovery(bool enabled);
    void set_checkpoint_interval_seconds(int seconds);

    // Diagnostics and reporting
    std::vector<ErrorContext> get_recent_errors(size_t max_count = 100) const;
    std::string generate_diagnostic_report() const;
    void export_error_log(const std::string& file_path) const;

private:
    ErrorRecoveryManager() = default;
    ~ErrorRecoveryManager() = default;
    ErrorRecoveryManager(const ErrorRecoveryManager&) = delete;
    ErrorRecoveryManager& operator=(const ErrorRecoveryManager&) = delete;

    // Internal state
    SystemState system_state_;
    std::vector<ErrorContext> error_history_;
    std::unordered_map<std::string, std::vector<RecoveryAction>> recovery_actions_;
    std::unordered_map<std::string, std::string> checkpoints_;
    std::unordered_map<std::string, std::vector<double>> performance_metrics_;

    // Configuration
    size_t max_memory_usage_mb_ = 8192; // 8GB default
    size_t memory_warning_threshold_mb_ = 6144; // 75% of max
    size_t memory_critical_threshold_mb_ = 7680; // 94% of max
    bool auto_recovery_enabled_ = true;
    int checkpoint_interval_seconds_ = 30;

    // Error thresholds per severity level
    std::unordered_map<ErrorSeverity, size_t> error_thresholds_ = {
        {ErrorSeverity::WARNING, 100},
        {ErrorSeverity::RECOVERABLE, 20},
        {ErrorSeverity::CRITICAL, 5},
        {ErrorSeverity::FATAL, 1}
    };

    // Internal methods
    bool execute_recovery_strategy(const ErrorContext& context, RecoveryStrategy strategy);
    void update_system_stability();
    void cleanup_old_errors();
    void trigger_emergency_procedures();
    std::string generate_error_signature(const ErrorContext& context) const;
    bool should_trigger_recovery(const ErrorContext& context) const;
};

// Convenience macros for error reporting
#define MAKO_ERROR_WARNING(component, message, ...) \
    mako::core::system::ErrorRecoveryManager::instance().handle_error({ \
        "WARN_" + std::string(component), \
        message, \
        component, \
        mako::core::system::ErrorRecoveryManager::ErrorSeverity::WARNING, \
        std::chrono::system_clock::now(), \
        0, \
        __FUNCTION__, \
        {__VA_ARGS__} \
    })

#define MAKO_ERROR_RECOVERABLE(component, message, ...) \
    mako::core::system::ErrorRecoveryManager::instance().handle_error({ \
        "RECV_" + std::string(component), \
        message, \
        component, \
        mako::core::system::ErrorRecoveryManager::ErrorSeverity::RECOVERABLE, \
        std::chrono::system_clock::now(), \
        0, \
        __FUNCTION__, \
        {__VA_ARGS__} \
    })

#define MAKO_ERROR_CRITICAL(component, message, ...) \
    mako::core::system::ErrorRecoveryManager::instance().handle_error({ \
        "CRIT_" + std::string(component), \
        message, \
        component, \
        mako::core::system::ErrorRecoveryManager::ErrorSeverity::CRITICAL, \
        std::chrono::system_clock::now(), \
        0, \
        __FUNCTION__, \
        {__VA_ARGS__} \
    })

} // namespace mako::core::system

#endif // MAKO_ERROR_RECOVERY_MANAGER_HPP