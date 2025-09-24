/**
 * @file thread_safe_slicer_app.hpp
 * @brief Thread-Safe Slicer Application Wrapper
 *
 * This header provides thread-safe wrappers for the main application
 * to ensure safe concurrent access to shared resources.
 */

#pragma once

#include "slicer_app.hpp"
#include "../threading/thread_safe_application_state.hpp"
#include "../threading/thread_safe_wrapper.hpp"
#include "../threading/enhanced_error_handling.hpp"
#include <memory>
#include <mutex>

namespace turbo_snail {

/**
 * @brief Thread-safe wrapper for the main slicer application
 */
class ThreadSafeSlicerApp {
public:
    ThreadSafeSlicerApp();
    ~ThreadSafeSlicerApp();

    // Thread-safe initialization and cleanup
    bool initialize();
    void shutdown();

    // Thread-safe mesh operations
    std::string load_mesh_thread_safe(const std::string& filename);
    std::string remove_mesh_thread_safe(const std::string& mesh_id);
    std::vector<std::string> get_mesh_ids_thread_safe() const;

    // Thread-safe slicing operations
    std::string slice_mesh_thread_safe(const std::string& mesh_id);
    std::string slice_mesh_async_thread_safe(const std::string& mesh_id);

    // Thread-safe configuration
    void update_config_thread_safe(const config::PrintConfig& config);
    config::PrintConfig get_config_thread_safe() const;

    // Thread-safe state management
    void set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState state, const std::string& message = "");
    threading::ThreadSafeApplicationState::AppState get_app_state_thread_safe() const;
    std::string get_state_message_thread_safe() const;

    // Thread-safe progress tracking
    void update_progress_thread_safe(double progress);
    double get_progress_thread_safe() const;

    // Thread-safe batch operations
    std::string start_batch_thread_safe(const std::vector<std::string>& file_paths);
    std::string get_batch_progress_thread_safe(const std::string& batch_id) const;
    bool cancel_batch_thread_safe(const std::string& batch_id);

    // Thread-safe statistics
    std::string get_performance_report_thread_safe() const;
    void reset_stats_thread_safe();

    // Thread-safe error handling
    void handle_error_thread_safe(const std::exception& e, const std::string& context);
    std::vector<utils::ErrorInfo> get_recent_errors_thread_safe() const;

private:
    // Core application instance
    std::unique_ptr<SlicerApp> app_;

    // Thread safety components
    threading::ThreadSafeApplicationState app_state_;
    threading::ThreadSafeMeshManager mesh_manager_;
    threading::ThreadSafePrintConfigManager config_manager_;
    threading::ThreadSafeProgress progress_tracker_;
    threading::ThreadSafeBatchState batch_state_;

    // Thread safety
    mutable std::mutex app_mutex_;
    threading::ThreadSafeFlag operation_in_progress_;

    // Error handling
    threading::ThreadSafeExceptionHandler exception_handler_;
    threading::ThreadSafeCircuitBreaker app_circuit_breaker_;

    // Thread-safe operation execution
    template<typename F>
    auto execute_app_operation(const std::string& operation_name, F&& operation)
        -> decltype(operation());

    // Helper methods
    void validate_app_thread_safety() const;
    void cleanup_resources_thread_safe();
};

} // namespace turbo_snail