/**
 * @file parallel_processing.hpp
 * @brief Parallel processing infrastructure for TurboSnail
 *
 * This module provides threading infrastructure for parallel processing
 * including thread pools, work queues, and synchronization primitives.
 */

#ifndef PARALLEL_PROCESSING_HPP
#define PARALLEL_PROCESSING_HPP

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>
#include <atomic>
#include <memory>
#include <stdexcept>
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace threading {

/**
 * @brief Thread-safe work queue for task distribution
 */
template<typename T>
class ThreadSafeQueue {
public:
    ThreadSafeQueue() = default;
    ~ThreadSafeQueue() = default;

    void push(T item) {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(std::move(item));
        condition_.notify_one();
    }

    bool try_pop(T& item) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty()) {
            return false;
        }
        item = std::move(queue_.front());
        queue_.pop();
        return true;
    }

    void pop() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!queue_.empty()) {
            queue_.pop();
        }
    }

    bool wait_and_pop(T& item) {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait(lock, [this] { return !queue_.empty(); });
        item = std::move(queue_.front());
        queue_.pop();
        return true;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

    T& front() {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.front();
    }

private:
    mutable std::mutex mutex_;
    std::queue<T> queue_;
    std::condition_variable condition_;
};

/**
 * @brief Thread pool for parallel task execution
 */
class ThreadPool {
public:
    explicit ThreadPool(size_t num_threads = std::thread::hardware_concurrency());
    ~ThreadPool();

    // Thread pool is not copyable
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    template<typename F, typename... Args>
    auto enqueue(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type>;

    void wait_for_all_tasks();
    size_t get_active_thread_count() const;
    size_t get_total_thread_count() const;
    size_t get_pending_task_count() const;

private:
    void worker_thread();

    std::vector<std::thread> workers_;
    ThreadSafeQueue<std::function<void()>> tasks_;

    std::atomic<bool> stop_;
    std::atomic<size_t> active_threads_;
    mutable std::mutex mutex_;
    std::condition_variable finished_condition_;
};

template<typename F, typename... Args>
auto ThreadPool::enqueue(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type> {
    using return_type = typename std::result_of<F(Args...)>::type;

    auto task = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );

    std::future<return_type> result = task->get_future();

    if (stop_) {
        throw std::runtime_error("ThreadPool is stopped");
    }

    tasks_.push([task](){ (*task)(); });
    return result;
}

/**
 * @brief Parallel for loop implementation
 */
template<typename Iterator, typename Function>
void parallel_for(Iterator begin, Iterator end, Function&& func, size_t num_threads = std::thread::hardware_concurrency()) {
    ThreadPool pool(num_threads);

    size_t total_size = std::distance(begin, end);
    size_t chunk_size = std::max(total_size / num_threads, static_cast<size_t>(1));

    std::vector<std::future<void>> futures;

    for (size_t i = 0; i < num_threads && begin < end; ++i) {
        Iterator chunk_end = begin;
        std::advance(chunk_end, std::min(chunk_size, static_cast<size_t>(std::distance(begin, end))));

        futures.emplace_back(
            pool.enqueue([begin, chunk_end, &func]() {
                std::for_each(begin, chunk_end, func);
            })
        );

        begin = chunk_end;
    }

    for (auto& future : futures) {
        future.wait();
    }
}

/**
 * @brief Parallel transform implementation
 */
template<typename InputIterator, typename OutputIterator, typename Function>
void parallel_transform(InputIterator begin, InputIterator end, OutputIterator out, Function&& func, size_t num_threads = std::thread::hardware_concurrency()) {
    ThreadPool pool(num_threads);

    size_t total_size = std::distance(begin, end);
    size_t chunk_size = std::max(total_size / num_threads, static_cast<size_t>(1));

    std::vector<std::future<void>> futures;

    for (size_t i = 0; i < num_threads && begin < end; ++i) {
        InputIterator chunk_end = begin;
        std::advance(chunk_end, std::min(chunk_size, static_cast<size_t>(std::distance(begin, end))));

        futures.emplace_back(
            pool.enqueue([begin, chunk_end, out, &func]() {
                std::transform(begin, chunk_end, out, func);
            })
        );

        begin = chunk_end;
        std::advance(out, std::min(chunk_size, static_cast<size_t>(std::distance(chunk_end, end))));
    }

    for (auto& future : futures) {
        future.wait();
    }
}

/**
 * @brief Parallel reduction implementation
 */
template<typename Iterator, typename Function, typename ValueType>
ValueType parallel_reduce(Iterator begin, Iterator end, Function&& func, ValueType init, size_t num_threads = std::thread::hardware_concurrency()) {
    ThreadPool pool(num_threads);

    size_t total_size = std::distance(begin, end);
    size_t chunk_size = std::max(total_size / num_threads, static_cast<size_t>(1));

    std::vector<std::future<ValueType>> futures;

    for (size_t i = 0; i < num_threads && begin < end; ++i) {
        Iterator chunk_end = begin;
        std::advance(chunk_end, std::min(chunk_size, static_cast<size_t>(std::distance(begin, end))));

        futures.emplace_back(
            pool.enqueue([begin, chunk_end, &func]() {
                return std::accumulate(begin, chunk_end, ValueType{}, func);
            })
        );

        begin = chunk_end;
    }

    ValueType result = init;
    for (auto& future : futures) {
        result = func(result, future.get());
    }

    return result;
}

/**
 * @brief Work stealing task scheduler for load balancing
 */
class WorkStealingScheduler {
public:
    explicit WorkStealingScheduler(size_t num_threads = std::thread::hardware_concurrency());
    ~WorkStealingScheduler();

    template<typename F, typename... Args>
    auto enqueue(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type>;

    void wait_for_all_tasks();
    size_t get_thread_count() const;

private:
    void worker_thread(size_t thread_id);
    bool try_steal_work(std::function<void()>& task);

    std::vector<std::thread> workers_;
    std::vector<ThreadSafeQueue<std::function<void()>>> local_queues_;

    std::atomic<bool> stop_;
    std::atomic<size_t> next_worker_;
    std::mutex mutex_;
    std::condition_variable finished_condition_;
};

template<typename F, typename... Args>
auto WorkStealingScheduler::enqueue(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type> {
    using return_type = typename std::result_of<F(Args...)>::type;

    auto task = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );

    std::future<return_type> result = task->get_future();

    if (stop_) {
        throw std::runtime_error("WorkStealingScheduler is stopped");
    }

    // Round-robin assignment to local queues
    size_t thread_id = next_worker_++ % workers_.size();
    local_queues_[thread_id].push([task](){ (*task)(); });

    return result;
}

/**
 * @brief Parallel processing utilities
 */
namespace parallel {
    template<typename Container, typename Function>
    void for_each(Container& container, Function&& func, size_t num_threads = std::thread::hardware_concurrency()) {
        parallel_for(std::begin(container), std::end(container), std::forward<Function>(func), num_threads);
    }

    template<typename Container, typename Function>
    void transform(const Container& input, Container& output, Function&& func, size_t num_threads = std::thread::hardware_concurrency()) {
        parallel_transform(std::begin(input), std::end(input), std::begin(output), std::forward<Function>(func), num_threads);
    }

    template<typename Container, typename Function, typename ValueType>
    ValueType reduce(const Container& container, Function&& func, ValueType init, size_t num_threads = std::thread::hardware_concurrency()) {
        return parallel_reduce(std::begin(container), std::end(container), std::forward<Function>(func), init, num_threads);
    }
}

} // namespace threading
} // namespace turbo_snail

#endif // PARALLEL_PROCESSING_HPP