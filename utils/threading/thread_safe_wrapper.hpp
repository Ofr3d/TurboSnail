/**
 * @file thread_safe_wrapper.hpp
 * @brief Thread Safety Improvements for TurboSnail Components
 *
 * This header provides thread-safe wrappers and utilities for critical components
 * to prevent race conditions and ensure proper synchronization.
 */

#pragma once

#include <mutex>
#include <atomic>
#include <memory>
#include <condition_variable>
#include <functional>
#include <stdexcept>
#include "../utils/error_handling.hpp"

namespace turbo_snail {
namespace threading {

/**
 * @brief Thread-safe wrapper for any resource with RAII locking
 */
template<typename T>
class ThreadSafeWrapper {
public:
    ThreadSafeWrapper(T&& value) : value_(std::move(value)) {}
    ThreadSafeWrapper(const T& value) : value_(value) {}

    template<typename F>
    auto with_lock(F&& func) -> decltype(func(value_)) {
        std::lock_guard<std::mutex> lock(mutex_);
        return func(value_);
    }

    template<typename F>
    auto with_lock(F&& func) const -> decltype(func(value_)) {
        std::lock_guard<std::mutex> lock(mutex_);
        return func(value_);
    }

    T get_copy() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return value_;
    }

    void set(T&& new_value) {
        std::lock_guard<std::mutex> lock(mutex_);
        value_ = std::move(new_value);
    }

    void set(const T& new_value) {
        std::lock_guard<std::mutex> lock(mutex_);
        value_ = new_value;
    }

private:
    mutable std::mutex mutex_;
    T value_;
};

/**
 * @brief Thread-safe counter with atomic operations
 */
class AtomicCounter {
public:
    AtomicCounter(int64_t initial = 0) : counter_(initial) {}

    void increment() { counter_.fetch_add(1, std::memory_order_relaxed); }
    void decrement() { counter_.fetch_sub(1, std::memory_order_relaxed); }
    int64_t get() const { return counter_.load(std::memory_order_relaxed); }
    void set(int64_t value) { counter_.store(value, std::memory_order_relaxed); }
    bool compare_exchange(int64_t expected, int64_t desired) {
        return counter_.compare_exchange_weak(expected, desired, std::memory_order_relaxed);
    }

private:
    std::atomic<int64_t> counter_;
};

/**
 * @brief Thread-safe flag for state management
 */
class ThreadSafeFlag {
public:
    ThreadSafeFlag(bool initial = false) : flag_(initial) {}

    void set(bool value) { flag_.store(value, std::memory_order_relaxed); }
    bool get() const { return flag_.load(std::memory_order_relaxed); }
    bool compare_exchange(bool expected, bool desired) {
        return flag_.compare_exchange_weak(expected, desired, std::memory_order_relaxed);
    }

private:
    std::atomic<bool> flag_;
};

/**
 * @brief Thread-safe event notification system
 */
class ThreadSafeEvent {
public:
    void notify() {
        std::lock_guard<std::mutex> lock(mutex_);
        notified_ = true;
        condition_.notify_all();
    }

    void wait() {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait(lock, [this] { return notified_; });
        notified_ = false;
    }

    template<typename Rep, typename Period>
    bool wait_for(const std::chrono::duration<Rep, Period>& timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        bool result = condition_.wait_for(lock, timeout, [this] { return notified_; });
        if (result) notified_ = false;
        return result;
    }

    bool is_notified() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return notified_;
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    bool notified_ = false;
};

/**
 * @brief Thread-safe resource pool with automatic cleanup
 */
template<typename T, typename Creator, typename Destructor>
class ThreadSafeResourcePool {
public:
    ThreadSafeResourcePool(Creator creator, Destructor destructor, size_t max_size = 10)
        : creator_(creator), destructor_(destructor), max_size_(max_size) {}

    ~ThreadSafeResourcePool() {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& resource : pool_) {
            destructor_(resource);
        }
    }

    std::shared_ptr<T> acquire() {
        std::lock_guard<std::mutex> lock(mutex_);

        if (pool_.empty()) {
            try {
                auto resource = creator_();
                return std::shared_ptr<T>(resource, [this](T* ptr) {
                    release(ptr);
                });
            } catch (const std::exception& e) {
                utils::ErrorHandler::instance().report_error(
                    utils::ErrorCategory::MEMORY_SYSTEM,
                    utils::ErrorSeverity::ERROR_RECOVERABLE,
                    "Failed to create resource in pool",
                    e.what(),
                    "ThreadSafeResourcePool::acquire"
                );
                throw;
            }
        }

        auto resource = pool_.back();
        pool_.pop_back();

        return std::shared_ptr<T>(resource, [this](T* ptr) {
            release(ptr);
        });
    }

private:
    void release(T* resource) {
        std::lock_guard<std::mutex> lock(mutex_);

        if (pool_.size() < max_size_) {
            pool_.push_back(resource);
        } else {
            destructor_(resource);
        }
    }

    std::vector<T*> pool_;
    Creator creator_;
    Destructor destructor_;
    size_t max_size_;
    mutable std::mutex mutex_;
};

/**
 * @brief Thread-safe operation wrapper with error handling
 */
template<typename F>
auto execute_thread_safe(F&& operation, const std::string& operation_name)
    -> decltype(operation()) {

    static std::mutex operation_mutex;

    try {
        std::lock_guard<std::mutex> lock(operation_mutex);
        auto result = operation();
        return result;
    } catch (const std::exception& e) {
        utils::ErrorHandler::instance().handle_exception(e, operation_name);
        throw;
    }
}

/**
 * @brief Thread-safe cache with automatic cleanup
 */
template<typename Key, typename Value, typename Hash = std::hash<Key>>
class ThreadSafeCache {
public:
    ThreadSafeCache(size_t max_size = 1000) : max_size_(max_size) {}

    void put(const Key& key, const Value& value) {
        std::lock_guard<std::mutex> lock(mutex_);

        if (cache_.size() >= max_size_) {
            cache_.clear(); // Simple LRU: clear when full
        }

        cache_[key] = value;
    }

    bool get(const Key& key, Value& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            value = it->second;
            return true;
        }
        return false;
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        cache_.clear();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return cache_.size();
    }

private:
    std::unordered_map<Key, Value, Hash> cache_;
    size_t max_size_;
    mutable std::mutex mutex_;
};

/**
 * @brief Thread-safe progress tracker
 */
class ThreadSafeProgress {
public:
    ThreadSafeProgress(double initial = 0.0) : progress_(initial) {}

    void update(double new_progress) {
        std::lock_guard<std::mutex> lock(mutex_);
        progress_ = std::clamp(new_progress, 0.0, 1.0);
        condition_.notify_all();
    }

    double get() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return progress_;
    }

    void wait_for_progress(double target) {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait(lock, [this, target] { return progress_ >= target; });
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    double progress_;
};

} // namespace threading
} // namespace turbo_snail