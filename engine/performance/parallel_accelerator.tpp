/**
 * @file parallel_accelerator.tpp
 * @brief Template implementations for parallel processing utilities
 */

#pragma once

namespace turbo_snail {
namespace performance {
namespace ParallelUtils {

template<typename Function>
void parallel_for(size_t start, size_t end, size_t chunk_size, Function func,
                 ParallelEngine& engine) {

    if (start >= end || chunk_size == 0) return;

    size_t total_work = end - start;
    size_t num_threads = std::thread::hardware_concurrency();
    auto work_distribution = calculate_work_distribution(total_work, num_threads, chunk_size);

    std::atomic<size_t> tasks_completed{0};
    std::condition_variable cv;
    std::mutex cv_mutex;

    // Submit parallel tasks
    for (const auto& work : work_distribution) {
        ParallelTask for_task(ParallelTask::Type::CUSTOM,
            [func, work, start, &tasks_completed, &cv]() {
                for (size_t i = work.first; i < work.second; ++i) {
                    func(start + i);
                }

                size_t completed = ++tasks_completed;
                if (completed == work_distribution.size()) {
                    cv.notify_one();
                }
            }, 1);

        engine.submit_task(for_task);
    }

    // Wait for all tasks to complete
    std::unique_lock<std::mutex> lock(cv_mutex);
    cv.wait(lock, [&tasks_completed, &work_distribution] {
        return tasks_completed.load() == work_distribution.size();
    });
}

template<typename T, typename ReduceFunc>
T parallel_reduce(const std::vector<T>& data, T initial, ReduceFunc func,
                  ParallelEngine& engine) {

    if (data.empty()) return initial;

    size_t num_threads = std::thread::hardware_concurrency();
    size_t chunk_size = std::max(size_t(1), data.size() / (2 * num_threads));

    std::vector<T> partial_results(num_threads, initial);
    std::atomic<size_t> tasks_completed{0};
    std::condition_variable cv;
    std::mutex cv_mutex;

    auto work_distribution = calculate_work_distribution(data.size(), num_threads, chunk_size);

    // Submit parallel reduction tasks
    for (size_t thread_idx = 0; thread_idx < work_distribution.size(); ++thread_idx) {
        const auto& work = work_distribution[thread_idx];

        ParallelTask reduce_task(ParallelTask::Type::CUSTOM,
            [func, &data, &partial_results, thread_idx, work, &tasks_completed, &cv]() {
                T thread_result = initial;
                for (size_t i = work.first; i < work.second; ++i) {
                    thread_result = func(thread_result, data[i]);
                }
                partial_results[thread_idx] = thread_result;

                size_t completed = ++tasks_completed;
                if (completed == work_distribution.size()) {
                    cv.notify_one();
                }
            }, 1);

        engine.submit_task(reduce_task);
    }

    // Wait for all partial reductions to complete
    std::unique_lock<std::mutex> lock(cv_mutex);
    cv.wait(lock, [&tasks_completed, &work_distribution] {
        return tasks_completed.load() == work_distribution.size();
    });

    // Combine partial results
    T final_result = initial;
    for (size_t i = 0; i < work_distribution.size(); ++i) {
        final_result = func(final_result, partial_results[i]);
    }

    return final_result;
}

template<typename InputIt, typename OutputIt, typename TransformFunc>
void parallel_transform(InputIt first, InputIt last, OutputIt result,
                       TransformFunc func, ParallelEngine& engine) {

    size_t distance = std::distance(first, last);
    if (distance == 0) return;

    size_t num_threads = std::thread::hardware_concurrency();
    size_t chunk_size = std::max(size_t(1), distance / (2 * num_threads));

    auto work_distribution = calculate_work_distribution(distance, num_threads, chunk_size);
    std::atomic<size_t> tasks_completed{0};
    std::condition_variable cv;
    std::mutex cv_mutex;

    // Submit parallel transform tasks
    for (size_t thread_idx = 0; thread_idx < work_distribution.size(); ++thread_idx) {
        const auto& work = work_distribution[thread_idx];

        ParallelTask transform_task(ParallelTask::Type::CUSTOM,
            [func, first, result, work, &tasks_completed, &cv]() {
                InputIt input_start = first;
                std::advance(input_start, work.first);
                InputIt input_end = first;
                std::advance(input_end, work.second);

                OutputIt output_start = result;
                std::advance(output_start, work.first);

                std::transform(input_start, input_end, output_start, func);

                size_t completed = ++tasks_completed;
                if (completed == work_distribution.size()) {
                    cv.notify_one();
                }
            }, 1);

        engine.submit_task(transform_task);
    }

    // Wait for all transforms to complete
    std::unique_lock<std::mutex> lock(cv_mutex);
    cv.wait(lock, [&tasks_completed, &work_distribution] {
        return tasks_completed.load() == work_distribution.size();
    });
}

} // namespace ParallelUtils
} // namespace performance
} // namespace turbo_snail