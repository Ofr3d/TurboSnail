/**
 * @file enhanced_error_handling.hpp
 * @brief Enhanced Error Handling System with Thread Safety
 *
 * This module provides thread-safe error handling mechanisms specifically
 * designed for the complex threading requirements of TurboSnail.
 */

#pragma once

#include "../utils/error_handling.hpp"
#include "thread_safe_wrapper.hpp"
#include <mutex>
#include <condition_variable>
#include <queue>
#include <atomic>
#include <thread>
#include <future>

namespace turbo_snail {
namespace threading {

/**
 * @brief Thread-safe error queue for background error processing
 */
class ThreadSafeErrorQueue {
public:
    void push_error(const utils::ErrorInfo& error_info) {
        std::lock_guard<std::mutex> lock(mutex_);
        error_queue_.push(error_info);
        condition_.notify_one();
    }

    bool pop_error(utils::ErrorInfo& error_info, std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (condition_.wait_for(lock, timeout, [this] { return !error_queue_.empty(); })) {
            error_info = error_queue_.front();
            error_queue_.pop();
            return true;
        }
        return false;
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return error_queue_.size();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        std::queue<utils::ErrorInfo> empty;
        error_queue_.swap(empty);
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::queue<utils::ErrorInfo> error_queue_;
};

/**
 * @brief Thread-safe exception handler for parallel operations
 */
class ThreadSafeExceptionHandler {
public:
    void handle_exception(const std::string& operation_name, const std::exception& e) {
        std::lock_guard<std::mutex> lock(mutex_);

        // Create error info from exception
        utils::ErrorInfo error_info;
        error_info.category = utils::ErrorCategory::UNKNOWN;
        error_info.severity = utils::ErrorSeverity::ERROR_RECOVERABLE;
        error_info.error_message = e.what();
        error_info.user_message = "Error in " + operation_name + ": " + e.what();
        error_info.context = operation_name;
        error_info.timestamp = std::chrono::system_clock::now();

        // Add to error queue
        error_queue_.push_error(error_info);

        // Update statistics
        exception_count_++;
        last_exception_ = error_info;

        // Notify if we have too many exceptions
        if (exception_count_ > max_exceptions_) {
            utils::ErrorHandler::instance().report_error(
                utils::ErrorCategory::SYSTEM_RESOURCE,
                utils::ErrorSeverity::ERROR_FATAL,
                "Too many exceptions detected in parallel operations",
                "Exception limit exceeded: " + std::to_string(exception_count_),
                "ThreadSafeExceptionHandler::handle_exception"
            );
        }
    }

    template<typename F>
    auto execute_operation(const std::string& operation_name, F&& operation)
        -> decltype(operation()) {

        try {
            return operation();
        } catch (const std::exception& e) {
            handle_exception(operation_name, e);
            throw;
        }
    }

    template<typename F>
    auto execute_operation_async(const std::string& operation_name, F&& operation)
        -> std::future<decltype(operation())> {

        return std::async(std::launch::async, [this, operation_name, op = std::forward<F>(operation)]() {
            return execute_operation(operation_name, op);
        });
    }

    size_t get_exception_count() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return exception_count_;
    }

    utils::ErrorInfo get_last_exception() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return last_exception_;
    }

    void reset() {
        std::lock_guard<std::mutex> lock(mutex_);
        exception_count_ = 0;
        last_exception_ = utils::ErrorInfo();
        error_queue_.clear();
    }

    void set_max_exceptions(size_t max_exceptions) {
        max_exceptions_ = max_exceptions;
    }

private:
    mutable std::mutex mutex_;
    ThreadSafeErrorQueue error_queue_;
    std::atomic<size_t> exception_count_{0};
    utils::ErrorInfo last_exception_;
    size_t max_exceptions_ = 100;
};

/**
 * @brief Thread-safe retry mechanism with exponential backoff
 */
class ThreadSafeRetryHandler {
public:
    template<typename F>
    auto retry_operation(const std::string& operation_name, F&& operation,
                        size_t max_attempts = 3, std::chrono::milliseconds base_delay = std::chrono::milliseconds(100))
        -> decltype(operation()) {

        for (size_t attempt = 1; attempt <= max_attempts; ++attempt) {
            try {
                return operation();
            } catch (const std::exception& e) {
                if (attempt == max_attempts) {
                    utils::ErrorHandler::instance().handle_exception(e, operation_name + " (final attempt)");
                    throw;
                }

                // Log retry attempt
                utils::ErrorHandler::instance().report_error(
                    utils::ErrorCategory::SYSTEM_RESOURCE,
                    utils::ErrorSeverity::WARNING,
                    "Retrying operation: " + operation_name + " (attempt " + std::to_string(attempt) + "/" + std::to_string(max_attempts) + ")",
                    e.what(),
                    "ThreadSafeRetryHandler::retry_operation"
                );

                // Exponential backoff
                auto delay = base_delay * static_cast<int>(std::pow(2, attempt - 1));
                std::this_thread::sleep_for(delay);
            }
        }

        throw std::runtime_error("Retry operation failed");
    }

    template<typename F>
    auto retry_operation_async(const std::string& operation_name, F&& operation,
                              size_t max_attempts = 3, std::chrono::milliseconds base_delay = std::chrono::milliseconds(100))
        -> std::future<decltype(operation())> {

        return std::async(std::launch::async, [this, operation_name, op = std::forward<F>(operation), max_attempts, base_delay]() {
            return retry_operation(operation_name, op, max_attempts, base_delay);
        });
    }
};

/**
 * @brief Thread-safe circuit breaker for fault tolerance
 */
class ThreadSafeCircuitBreaker {
public:
    enum class State {
        CLOSED,    // Normal operation
        OPEN,      // Circuit is open, calls are blocked
        HALF_OPEN  // Testing if system has recovered
    };

    ThreadSafeCircuitBreaker(size_t failure_threshold = 5,
                           std::chrono::milliseconds timeout = std::chrono::milliseconds(60000))
        : failure_threshold_(failure_threshold), timeout_(timeout) {}

    template<typename F>
    auto execute(const std::string& operation_name, F&& operation)
        -> decltype(operation()) {

        State current_state = get_state();

        if (current_state == State::OPEN) {
            if (std::chrono::steady_clock::now() - last_failure_time_ > timeout_) {
                set_state(State::HALF_OPEN);
                current_state = State::HALF_OPEN;
            } else {
                throw std::runtime_error("Circuit breaker is open for operation: " + operation_name);
            }
        }

        try {
            auto result = operation();

            if (current_state == State::HALF_OPEN) {
                set_state(State::CLOSED);
                reset_failure_count();
            }

            return result;
        } catch (const std::exception& e) {
            handle_failure();
            throw;
        }
    }

    State get_state() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return state_;
    }

    size_t get_failure_count() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return failure_count_;
    }

    void reset() {
        std::lock_guard<std::mutex> lock(mutex_);
        state_ = State::CLOSED;
        failure_count_ = 0;
        last_failure_time_ = std::chrono::steady_clock::time_point();
    }

private:
    void handle_failure() {
        std::lock_guard<std::mutex> lock(mutex_);
        failure_count_++;
        last_failure_time_ = std::chrono::steady_clock::now();

        if (failure_count_ >= failure_threshold_) {
            state_ = State::OPEN;

            utils::ErrorHandler::instance().report_error(
                utils::ErrorCategory::SYSTEM_RESOURCE,
                utils::ErrorSeverity::WARNING,
                "Circuit breaker opened for operation due to repeated failures",
                "Failure threshold reached: " + std::to_string(failure_count_),
                "ThreadSafeCircuitBreaker::handle_failure"
            );
        }
    }

    void set_state(State new_state) {
        std::lock_guard<std::mutex> lock(mutex_);
        state_ = new_state;
    }

    void reset_failure_count() {
        std::lock_guard<std::mutex> lock(mutex_);
        failure_count_ = 0;
    }

    mutable std::mutex mutex_;
    State state_ = State::CLOSED;
    size_t failure_count_ = 0;
    size_t failure_threshold_;
    std::chrono::milliseconds timeout_;
    std::chrono::steady_clock::time_point last_failure_time_;
};

/**
 * @brief Thread-safe performance monitoring with error tracking
 */
class ThreadSafePerformanceMonitor {
public:
    struct OperationMetrics {
        std::chrono::microseconds execution_time{0};
        std::chrono::microseconds wait_time{0};
        size_t operation_count = 0;
        size_t error_count = 0;
        double success_rate = 1.0;
    };

    void record_operation(const std::string& operation_name,
                         std::chrono::microseconds execution_time,
                         std::chrono::microseconds wait_time = std::chrono::microseconds(0),
                         bool success = true) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto& metrics = metrics_[operation_name];
        metrics.execution_time += execution_time;
        metrics.wait_time += wait_time;
        metrics.operation_count++;

        if (!success) {
            metrics.error_count++;
        }

        metrics.success_rate = static_cast<double>(metrics.operation_count - metrics.error_count) /
                              static_cast<double>(metrics.operation_count);
    }

    OperationMetrics get_metrics(const std::string& operation_name) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = metrics_.find(operation_name);
        return it != metrics_.end() ? it->second : OperationMetrics();
    }

    std::vector<std::string> get_operation_names() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::string> names;
        for (const auto& pair : metrics_) {
            names.push_back(pair.first);
        }
        return names;
    }

    void reset_metrics(const std::string& operation_name = "") {
        std::lock_guard<std::mutex> lock(mutex_);
        if (operation_name.empty()) {
            metrics_.clear();
        } else {
            metrics_.erase(operation_name);
        }
    }

    std::string generate_performance_report() const {
        std::lock_guard<std::mutex> lock(mutex_);

        std::stringstream report;
        report << "=== Performance Report ===\n";
        report << "Total operations tracked: " << metrics_.size() << "\n\n";

        for (const auto& pair : metrics_) {
            const auto& name = pair.first;
            const auto& metrics = pair.second;

            report << "Operation: " << name << "\n";
            report << "  Count: " << metrics.operation_count << "\n";
            report << "  Success Rate: " << (metrics.success_rate * 100.0) << "%\n";
            report << "  Total Execution Time: " << metrics.execution_time.count() << " μs\n";
            report << "  Average Execution Time: " <<
                   (metrics.operation_count > 0 ? metrics.execution_time.count() / metrics.operation_count : 0) << " μs\n";
            report << "  Total Wait Time: " << metrics.wait_time.count() << " μs\n";
            report << "  Errors: " << metrics.error_count << "\n\n";
        }

        return report.str();
    }

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, OperationMetrics> metrics_;
};

/**
 * @brief Global thread-safe error handling instance
 */
extern ThreadSafeExceptionHandler g_thread_safe_exception_handler;
extern ThreadSafeRetryHandler g_thread_safe_retry_handler;
extern ThreadSafeCircuitBreaker g_thread_safe_circuit_breaker;
extern ThreadSafePerformanceMonitor g_thread_safe_performance_monitor;

} // namespace threading
} // namespace turbo_snail