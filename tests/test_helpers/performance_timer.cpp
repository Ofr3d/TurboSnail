/**
 * @file performance_timer.cpp
 * @brief Performance timing utilities for TurboSnail testing
 */

#include "performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>

namespace turbo_snail {
namespace testing {

// PerformanceTimer implementation
PerformanceTimer::PerformanceTimer() {
    reset();
}

void PerformanceTimer::reset() {
    start_time_ = std::chrono::high_resolution_clock::now();
    measurements_.clear();
}

void PerformanceTimer::lap() {
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration<double, std::milli>(now - start_time_).count();
    measurements_.push_back(duration);
}

double PerformanceTimer::elapsed_ms() const {
    auto now = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(now - start_time_).count();
}

double PerformanceTimer::average_ms() const {
    if (measurements_.empty()) {
        return elapsed_ms();
    }
    return std::accumulate(measurements_.begin(), measurements_.end(), 0.0) / measurements_.size();
}

double PerformanceTimer::min_ms() const {
    if (measurements_.empty()) {
        return elapsed_ms();
    }
    return *std::min_element(measurements_.begin(), measurements_.end());
}

double PerformanceTimer::max_ms() const {
    if (measurements_.empty()) {
        return elapsed_ms();
    }
    return *std::max_element(measurements_.begin(), measurements_.end());
}

size_t PerformanceTimer::measurement_count() const {
    return measurements_.size();
}

const std::vector<double>& PerformanceTimer::measurements() const {
    return measurements_;
}

// PerformanceMetrics implementation
PerformanceMetrics::PerformanceMetrics() {
    reset();
}

void PerformanceMetrics::reset() {
    measurements_.clear();
    min_time_ = std::numeric_limits<double>::max();
    max_time_ = 0.0;
    total_time_ = 0.0;
    count_ = 0;
}

void PerformanceMetrics::add_measurement(double time_ms) {
    measurements_.push_back(time_ms);
    min_time_ = std::min(min_time_, time_ms);
    max_time_ = std::max(max_time_, time_ms);
    total_time_ += time_ms;
    count_++;
}

double PerformanceMetrics::average_time() const {
    return count_ > 0 ? total_time_ / count_ : 0.0;
}

double PerformanceMetrics::min_time() const {
    return min_time_;
}

double PerformanceMetrics::max_time() const {
    return max_time_;
}

double PerformanceMetrics::total_time() const {
    return total_time_;
}

size_t PerformanceMetrics::measurement_count() const {
    return count_;
}

double PerformanceMetrics::standard_deviation() const {
    if (count_ < 2) {
        return 0.0;
    }

    double mean = average_time();
    double sum_squared_diff = 0.0;

    for (double time : measurements_) {
        double diff = time - mean;
        sum_squared_diff += diff * diff;
    }

    return std::sqrt(sum_squared_diff / count_);
}

double PerformanceMetrics::median_time() const {
    if (measurements_.empty()) {
        return 0.0;
    }

    std::vector<double> sorted = measurements_;
    std::sort(sorted.begin(), sorted.end());

    size_t middle = sorted.size() / 2;
    if (sorted.size() % 2 == 0) {
        return (sorted[middle - 1] + sorted[middle]) / 2.0;
    } else {
        return sorted[middle];
    }
}

double PerformanceMetrics::percentile_time(double percentile) const {
    if (measurements_.empty()) {
        return 0.0;
    }

    std::vector<double> sorted = measurements_;
    std::sort(sorted.begin(), sorted.end());

    double index = percentile / 100.0 * (sorted.size() - 1);
    size_t lower = static_cast<size_t>(std::floor(index));
    size_t upper = static_cast<size_t>(std::ceil(index));

    if (lower == upper) {
        return sorted[lower];
    } else {
        double weight = index - lower;
        return sorted[lower] * (1 - weight) + sorted[upper] * weight;
    }
}

const std::vector<double>& PerformanceMetrics::measurements() const {
    return measurements_;
}

// PerformanceBenchmark implementation
PerformanceBenchmark::PerformanceBenchmark(const std::string& name)
    : name_(name), max_time_ms_(0.0), warmup_runs_(0) {
}

PerformanceBenchmark::PerformanceBenchmark(const std::string& name, double max_time_ms, int warmup_runs)
    : name_(name), max_time_ms_(max_time_ms), warmup_runs_(warmup_runs) {
}

BenchmarkResult PerformanceBenchmark::run(const std::function<void()>& function, int iterations) {
    BenchmarkResult result;
    result.name = name_;
    result.iterations = iterations;
    result.max_time_limit_ms = max_time_ms_;

    // Warmup runs
    for (int i = 0; i < warmup_runs_; ++i) {
        function();
    }

    // Timed runs
    PerformanceTimer timer;
    for (int i = 0; i < iterations; ++i) {
        auto start = std::chrono::high_resolution_clock::now();
        function();
        auto end = std::chrono::high_resolution_clock::now();

        double duration = std::chrono::duration<double, std::milli>(end - start).count();
        result.metrics.add_measurement(duration);
    }

    result.total_time_ms = result.metrics.total_time();
    result.average_time_ms = result.metrics.average_time();
    result.min_time_ms = result.metrics.min_time();
    result.max_time_ms = result.metrics.max_time();
    result.passed = (max_time_ms_ <= 0.0) || (result.average_time_ms <= max_time_ms_);

    return result;
}

BenchmarkResult PerformanceBenchmark::run_once(const std::function<void()>& function) {
    return run(function, 1);
}

// ScopedPerformanceTimer implementation
ScopedPerformanceTimer::ScopedPerformanceTimer(const std::string& name, PerformanceMetrics* metrics)
    : name_(name), metrics_(metrics) {
    start_time_ = std::chrono::high_resolution_clock::now();
}

ScopedPerformanceTimer::~ScopedPerformanceTimer() {
    auto end_time = std::chrono::high_resolution_clock::now();
    double duration = std::chrono::duration<double, std::milli>(end_time - start_time_).count();

    std::cout << "[PERF] " << name_ << ": " << std::fixed << std::setprecision(2) << duration << "ms\n";

    if (metrics_) {
        metrics_->add_measurement(duration);
    }
}

// Performance assertion functions
void assert_execution_time_le(const std::string& test_name, double actual_time_ms, double max_time_ms) {
    EXPECT_LE(actual_time_ms, max_time_ms)
        << "Performance assertion failed for " << test_name << ": "
        << "Execution time " << actual_time_ms << "ms exceeds limit " << max_time_ms << "ms";
}

void assert_execution_time_ge(const std::string& test_name, double actual_time_ms, double min_time_ms) {
    EXPECT_GE(actual_time_ms, min_time_ms)
        << "Performance assertion failed for " << test_name << ": "
        << "Execution time " << actual_time_ms << "ms is below minimum " << min_time_ms << "ms";
}

void assert_performance_improvement(const std::string& test_name, double new_time_ms, double old_time_ms, double min_improvement_percent) {
    double improvement_percent = (old_time_ms - new_time_ms) / old_time_ms * 100.0;
    EXPECT_GE(improvement_percent, min_improvement_percent)
        << "Performance improvement assertion failed for " << test_name << ": "
        << "Improvement of " << improvement_percent << "% is below required " << min_improvement_percent << "%";
}

void assert_performance_regression(const std::string& test_name, double new_time_ms, double old_time_ms, double max_regression_percent) {
    double regression_percent = (new_time_ms - old_time_ms) / old_time_ms * 100.0;
    EXPECT_LE(regression_percent, max_regression_percent)
        << "Performance regression detected for " << test_name << ": "
        << "Regression of " << regression_percent << "% exceeds allowed " << max_regression_percent << "%";
}

// Performance test utilities
void measure_and_report(const std::string& name, const std::function<void()>& function, int iterations) {
    PerformanceBenchmark benchmark(name);
    auto result = benchmark.run(function, iterations);

    std::cout << "\n=== " << name << " PERFORMANCE RESULTS ===\n";
    std::cout << "Iterations: " << result.iterations << "\n";
    std::cout << "Total time: " << std::fixed << std::setprecision(2) << result.total_time_ms << "ms\n";
    std::cout << "Average time: " << result.average_time_ms << "ms\n";
    std::cout << "Min time: " << result.min_time_ms << "ms\n";
    std::cout << "Max time: " << result.max_time_ms << "ms\n";
    std::cout << "Standard deviation: " << result.metrics.standard_deviation() << "ms\n";
    std::cout << "Median time: " << result.metrics.median_time() << "ms\n";
    std::cout << "95th percentile: " << result.metrics.percentile_time(95.0) << "ms\n";
    std::cout << "99th percentile: " << result.metrics.percentile_time(99.0) << "ms\n";

    if (result.max_time_limit_ms > 0) {
        std::cout << "Time limit: " << result.max_time_limit_ms << "ms\n";
        std::cout << "Status: " << (result.passed ? "PASSED" : "FAILED") << "\n";
    }

    std::cout << "===========================================\n";
}

void compare_performance(const std::string& test_name, const std::function<void()>& function1, const std::function<void()>& function2, int iterations) {
    PerformanceBenchmark benchmark1(test_name + " (A)");
    PerformanceBenchmark benchmark2(test_name + " (B)");

    auto result1 = benchmark1.run(function1, iterations);
    auto result2 = benchmark2.run(function2, iterations);

    double speedup = result1.average_time_ms / result2.average_time_ms;
    double improvement_percent = (result1.average_time_ms - result2.average_time_ms) / result1.average_time_ms * 100.0;

    std::cout << "\n=== " << test_name << " PERFORMANCE COMPARISON ===\n";
    std::cout << "Iterations: " << iterations << "\n";
    std::cout << "Implementation A: " << result1.average_time_ms << "ms (avg)\n";
    std::cout << "Implementation B: " << result2.average_time_ms << "ms (avg)\n";
    std::cout << "Speedup: " << std::fixed << std::setprecision(2) << speedup << "x\n";
    std::cout << "Improvement: " << improvement_percent << "%\n";
    std::cout << "==============================================\n";
}

// Performance test macros
#define BENCHMARK(name, function, iterations, max_time_ms) \
    do { \
        turbo_snail::testing::PerformanceBenchmark benchmark(name, max_time_ms); \
        auto result = benchmark.run(function, iterations); \
        EXPECT_TRUE(result.passed) << "Benchmark " << name << " failed performance requirement"; \
        std::cout << "[BENCHMARK] " << name << ": " << result.average_time_ms << "ms avg (limit: " << max_time_ms << "ms)\n"; \
    } while(0)

#define MEASURE_PERFORMANCE(name, function, iterations) \
    turbo_snail::testing::measure_and_report(name, function, iterations)

#define SCOPED_PERFORMANCE_TIMER(name) \
    turbo_snail::testing::ScopedPerformanceTimer timer_##__LINE__(name)

#define ASSERT_PERFORMANCE_LE(test_name, actual_time, max_time) \
    turbo_snail::testing::assert_execution_time_le(test_name, actual_time, max_time)

#define ASSERT_PERFORMANCE_IMPROVEMENT(test_name, new_time, old_time, min_improvement_percent) \
    turbo_snail::testing::assert_performance_improvement(test_name, new_time, old_time, min_improvement_percent)

} // namespace testing
} // namespace turbo_snail