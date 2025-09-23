/**
 * @file global_threading_instances.cpp
 * @brief Global Threading System Instances
 *
 * This file initializes and manages global instances for the
 * thread-safe threading and error handling systems.
 */

#include "enhanced_error_handling.hpp"
#include "thread_safe_wrapper.hpp"
#include "thread_safe_application_state.hpp"
#include <memory>

namespace turbo_snail {
namespace threading {

// Global instances for thread-safe operations
ThreadSafeExceptionHandler g_thread_safe_exception_handler;
ThreadSafeRetryHandler g_thread_safe_retry_handler;
ThreadSafeCircuitBreaker g_thread_safe_circuit_breaker;
ThreadSafePerformanceMonitor g_thread_safe_performance_monitor;

// Global application state managers
std::unique_ptr<ThreadSafeApplicationState> g_app_state_manager;
std::unique_ptr<ThreadSafeMeshManager> g_mesh_manager;
std::unique_ptr<ThreadSafeSettingsManager> g_settings_manager;
std::unique_ptr<ThreadSafePrintConfigManager> g_config_manager;

// Thread-safe wrapper utilities
template<typename T>
class GlobalThreadSafeWrapper {
public:
    static GlobalThreadSafeWrapper& instance() {
        static GlobalThreadSafeWrapper instance;
        return instance;
    }

    void set(T&& value) {
        wrapper_.set(std::move(value));
    }

    void set(const T& value) {
        wrapper_.set(value);
    }

    T get_copy() const {
        return wrapper_.get_copy();
    }

    template<typename F>
    auto with_lock(F&& func) -> decltype(func(wrapper_.get_copy())) {
        return wrapper_.with_lock(std::forward<F>(func));
    }

    template<typename F>
    auto with_lock(F&& func) const -> decltype(func(wrapper_.get_copy())) {
        return wrapper_.with_lock(std::forward<F>(func));
    }

private:
    GlobalThreadSafeWrapper() = default;
    ~GlobalThreadSafeWrapper() = default;
    GlobalThreadSafeWrapper(const GlobalThreadSafeWrapper&) = delete;
    GlobalThreadSafeWrapper& operator=(const GlobalThreadSafeWrapper&) = delete;

    ThreadSafeWrapper<T> wrapper_;
};

// Global thread-safe state variables
static GlobalThreadSafeWrapper<bool> g_shutdown_requested;
static GlobalThreadSafeWrapper<bool> g_initialized;
static GlobalThreadSafeWrapper<bool> g_error_state;

// Initialization function
bool initialize_threading_system() {
    if (g_initialized.get_copy()) {
        return true; // Already initialized
    }

    try {
        // Configure circuit breaker with reasonable defaults
        g_thread_safe_circuit_breaker = ThreadSafeCircuitBreaker(10, std::chrono::milliseconds(60000));

        // Configure exception handler
        g_thread_safe_exception_handler.set_max_exceptions(100);

        // Create global application state managers
        g_app_state_manager = std::make_unique<ThreadSafeApplicationState>();
        g_mesh_manager = std::make_unique<ThreadSafeMeshManager>();
        g_settings_manager = std::make_unique<ThreadSafeSettingsManager>();
        g_config_manager = std::make_unique<ThreadSafePrintConfigManager>();

        // Set initial state
        g_shutdown_requested.set(false);
        g_initialized.set(true);
        g_error_state.set(false);

        // Log successful initialization
        auto& logger = utils::Logger::instance();
        logger.info("✅ Global threading system initialized successfully");
        logger.info("🔧 Thread-safe exception handler: Active");
        logger.info("🔧 Thread-safe retry handler: Active");
        logger.info("🔧 Thread-safe circuit breaker: Active");
        logger.info("🔧 Thread-safe performance monitor: Active");

        return true;

    } catch (const std::exception& e) {
        // Log initialization failure
        auto& logger = utils::Logger::instance();
        logger.error("❌ Failed to initialize global threading system: " + std::string(e.what()));

        g_error_state.set(true);
        return false;
    }
}

// Shutdown function
void shutdown_threading_system() {
    if (!g_initialized.get_copy()) {
        return; // Not initialized
    }

    try {
        // Set shutdown flag
        g_shutdown_requested.set(true);

        // Clean up global managers
        g_app_state_manager.reset();
        g_mesh_manager.reset();
        g_settings_manager.reset();
        g_config_manager.reset();

        // Reset circuit breaker to clear any open state
        g_thread_safe_circuit_breaker.reset();

        // Reset exception handler
        g_thread_safe_exception_handler.reset();

        // Generate final performance report
        std::string final_report = g_thread_safe_performance_monitor.generate_performance_report();
        auto& logger = utils::Logger::instance();
        logger.info("📊 Final Threading System Performance Report:\n" + final_report);

        // Set final state
        g_initialized.set(false);

        logger.info("✅ Global threading system shutdown successfully");

    } catch (const std::exception& e) {
        // Log shutdown failure but continue
        auto& logger = utils::Logger::instance();
        logger.error("⚠️ Error during threading system shutdown: " + std::string(e.what()));
    }
}

// Check if system is initialized
bool is_threading_system_initialized() {
    return g_initialized.get_copy();
}

// Check if shutdown is requested
bool is_shutdown_requested() {
    return g_shutdown_requested.get_copy();
}

// Check if system is in error state
bool is_system_in_error_state() {
    return g_error_state.get_copy();
}

// Get performance statistics
std::string get_threading_system_stats() {
    std::stringstream stats;

    stats << "=== Threading System Statistics ===\n";
    stats << "Initialized: " << (g_initialized.get_copy() ? "Yes" : "No") << "\n";
    stats << "Shutdown Requested: " << (g_shutdown_requested.get_copy() ? "Yes" : "No") << "\n";
    stats << "Error State: " << (g_error_state.get_copy() ? "Yes" : "No") << "\n";

    if (g_app_state_manager) {
        stats << "Application State: " << static_cast<int>(g_app_state_manager->get_state()) << "\n";
        stats << "State Message: " << g_app_state_manager->get_state_message() << "\n";
    }

    stats << "Exceptions Handled: " << g_thread_safe_exception_handler.get_exception_count() << "\n";
    stats << "Active Threads: " << std::thread::hardware_concurrency() << "\n";

    return stats.str();
}

// Global convenience functions for common operations
template<typename F>
auto execute_thread_safe_operation(const std::string& operation_name, F&& operation)
    -> decltype(operation()) {

    return g_thread_safe_circuit_breaker.execute(operation_name, [&operation_name, &operation]() {
        try {
            utils::PerformanceTimer timer;
            timer.start(operation_name);

            auto result = operation();

            auto duration = timer.end(operation_name);
            g_thread_safe_performance_monitor.record_operation(
                operation_name, duration, std::chrono::microseconds(0), true);

            return result;

        } catch (const std::exception& e) {
            g_thread_safe_exception_handler.handle_exception(operation_name, e);
            g_thread_safe_performance_monitor.record_operation(
                operation_name, std::chrono::microseconds(0), std::chrono::microseconds(0), false);
            throw;
        }
    });
}

template<typename F>
auto execute_with_retry(const std::string& operation_name, F&& operation, size_t max_attempts = 3)
    -> decltype(operation()) {

    return g_thread_safe_retry_handler.retry_operation(operation_name, std::forward<F>(operation), max_attempts);
}

// Force template instantiation for common types
template auto execute_thread_safe_operation<int>(const std::string&, std::function<int()>) -> int;
template auto execute_thread_safe_operation<void>(const std::string&, std::function<void()>) -> void;
template auto execute_thread_safe_operation<std::string>(const std::string&, std::function<std::string()>) -> std::string;

template auto execute_with_retry<int>(const std::string&, std::function<int()>, size_t) -> int;
template auto execute_with_retry<void>(const std::string&, std::function<void()>, size_t) -> void;
template auto execute_with_retry<std::string>(const std::string&, std::function<std::string()>, size_t) -> std::string;

} // namespace threading
} // namespace turbo_snail