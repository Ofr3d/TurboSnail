/**
 * @file parallel_processing.cpp
 * @brief Implementation of parallel processing infrastructure
 */

#include "parallel_processing.hpp"
#include <algorithm>
#include <iostream>

namespace turbo_snail {
namespace threading {

ThreadPool::ThreadPool(size_t num_threads) : stop_(false), active_threads_(0) {
    workers_.reserve(num_threads);

    for (size_t i = 0; i < num_threads; ++i) {
        workers_.emplace_back([this] { worker_thread(); });
    }
}

ThreadPool::~ThreadPool() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
    }

    // Notify all threads to wake up and exit
    for (size_t i = 0; i < workers_.size(); ++i) {
        tasks_.push(std::function<void()>()); // Push empty task to wake up threads
    }

    // Wait for all threads to finish
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

void ThreadPool::worker_thread() {
    while (true) {
        std::function<void()> task;

        {
            std::unique_lock<std::mutex> lock(mutex_);

            if (tasks_.empty() && !stop_) {
                active_threads_--;
                finished_condition_.notify_one();
                tasks_.condition_.wait(lock, [this] { return !tasks_.empty() || stop_; });
                active_threads_++;
            }

            if (stop_ && tasks_.empty()) {
                return;
            }

            if (!tasks_.empty()) {
                task = std::move(tasks_.front());
                tasks_.pop();
            }
        }

        if (task) {
            try {
                task();
            } catch (const std::exception& e) {
                // Log error but continue processing
                std::cerr << "ThreadPool task exception: " << e.what() << std::endl;
            } catch (...) {
                std::cerr << "ThreadPool task unknown exception" << std::endl;
            }
        }
    }
}

void ThreadPool::wait_for_all_tasks() {
    std::unique_lock<std::mutex> lock(mutex_);
    finished_condition_.wait(lock, [this] {
        return tasks_.empty() && active_threads_ == 0;
    });
}

size_t ThreadPool::get_active_thread_count() const {
    return active_threads_.load();
}

size_t ThreadPool::get_total_thread_count() const {
    return workers_.size();
}

size_t ThreadPool::get_pending_task_count() const {
    return tasks_.size();
}

WorkStealingScheduler::WorkStealingScheduler(size_t num_threads) : stop_(false), next_worker_(0) {
    local_queues_.resize(num_threads);
    workers_.reserve(num_threads);

    for (size_t i = 0; i < num_threads; ++i) {
        workers_.emplace_back([this, i] { worker_thread(i); });
    }
}

WorkStealingScheduler::~WorkStealingScheduler() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
    }

    // Notify all threads to exit
    for (auto& queue : local_queues_) {
        queue.push(std::function<void()>()); // Wake up threads
    }

    // Wait for all threads to finish
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

void WorkStealingScheduler::worker_thread(size_t thread_id) {
    while (true) {
        std::function<void()> task;
        bool got_task = false;

        // Try to get work from local queue first
        got_task = local_queues_[thread_id].try_pop(task);

        // If no local work, try to steal from other queues
        if (!got_task) {
            got_task = try_steal_work(task);
        }

        // If still no work, wait for new work
        if (!got_task) {
            std::unique_lock<std::mutex> lock(mutex_);
            if (stop_) {
                return;
            }

            // Wait for a short time or until stop signal
            finished_condition_.wait_for(lock, std::chrono::milliseconds(1), [this] { return stop_; });

            if (stop_) {
                return;
            }

            continue;
        }

        // Execute the task
        try {
            task();
        } catch (const std::exception& e) {
            std::cerr << "WorkStealingScheduler task exception: " << e.what() << std::endl;
        } catch (...) {
            std::cerr << "WorkStealingScheduler task unknown exception" << std::endl;
        }
    }
}

bool WorkStealingScheduler::try_steal_work(std::function<void()>& task) {
    // Try to steal work from other threads in round-robin fashion
    size_t num_queues = local_queues_.size();
    size_t start_queue = (next_worker_++ % (num_queues - 1)) + 1; // Skip current thread

    for (size_t i = 0; i < num_queues; ++i) {
        size_t queue_index = (start_queue + i) % num_queues;

        if (local_queues_[queue_index].try_pop(task)) {
            return true;
        }
    }

    return false;
}

void WorkStealingScheduler::wait_for_all_tasks() {
    std::unique_lock<std::mutex> lock(mutex_);
    finished_condition_.wait(lock, [this] {
        // Check if all queues are empty
        for (const auto& queue : local_queues_) {
            if (!queue.empty()) {
                return false;
            }
        }
        return true;
    });
}

size_t WorkStealingScheduler::get_thread_count() const {
    return workers_.size();
}

} // namespace threading
} // namespace turbo_snail