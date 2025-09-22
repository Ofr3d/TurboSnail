/**
 * @file performance_timer.hpp
 * @brief Header for performance timing utilities
 */

#ifndef TURBOSNAIL_PERFORMANCE_TIMER_HPP
#define TURBOSNAIL_PERFORMANCE_TIMER_HPP

#include <string>
#include <vector>
#include <functional>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <limits>
#include <algorithm>
#include <numeric>
#include <cmath>

namespace turbo_snail {
namespace testing {

// Performance timer for measuring execution time
class PerformanceTimer {
public:
    PerformanceTimer();

    void reset();
    void lap();
    double elapsed_ms() const;
    double average_ms() const;
    double min_ms() const;
    double max_ms() const;
    size_t measurement_count() const;
    const std::vector<double>& measurements() const;

private:
    std::chrono::high_resolution_clock::time_point start_time_;
    std::vector<double> measurements_;
};

// Performance metrics collection
class PerformanceMetrics {
public:
    PerformanceMetrics();

    void reset();
    void add_measurement(double time_ms);

    double average_time() const;
    double min_time() const;
    double max_time() const;
    double total_time() const;
    size_t measurement_count() const;
    double standard_deviation() const;
    double median_time() const;
    double percentile_time(double percentile) const;
    const std::vector<double>& measurements() const;

private:
    std::vector<double> measurements_;
    double min_time_;
    double max_time_;
    double total_time_;
    size_t count_;
};

// Benchmark result structure
struct BenchmarkResult {
    std::string name;
    int iterations;
    double total_time_ms;
    double average_time_ms;
    double min_time_ms;
    double max_time_ms;
    double max_time_limit_ms;
    PerformanceMetrics metrics;
    bool passed;
};

// Performance benchmark runner
class PerformanceBenchmark {
public:
    explicit PerformanceBenchmark(const std::string& name);
    PerformanceBenchmark(const std::string& name, double max_time_ms, int warmup_runs = 3);

    BenchmarkResult run(const std::function<void()>& function, int iterations = 10);
    BenchmarkResult run_once(const std::function<void()>& function);

private:
    std::string name_;
    double max_time_ms_;
    int warmup_runs_;
};

// Scoped performance timer that automatically reports on destruction
class ScopedPerformanceTimer {
public:
    ScopedPerformanceTimer(const std::string& name, PerformanceMetrics* metrics = nullptr);
    ~ScopedPerformanceTimer();

private:
    std::string name_;
    PerformanceMetrics* metrics_;
    std::chrono::high_resolution_clock::time_point start_time_;
};

// Performance assertion functions
void assert_execution_time_le(const std::string& test_name, double actual_time_ms, double max_time_ms);
void assert_execution_time_ge(const std::string& test_name, double actual_time_ms, double min_time_ms);
void assert_performance_improvement(const std::string& test_name, double new_time_ms, double old_time_ms, double min_improvement_percent);
void assert_performance_regression(const std::string& test_name, double new_time_ms, double old_time_ms, double max_regression_percent);

// Performance test utilities
void measure_and_report(const std::string& name, const std::function<void()>& function, int iterations = 10);
void compare_performance(const std::string& test_name, const std::function<void()>& function1, const std::function<void()>& function2, int iterations = 10);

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

#define ASSERT_PERFORMANCE_REGRESSION(test_name, new_time, old_time, max_regression_percent) \
    turbo_snail::testing::assert_performance_regression(test_name, new_time, old_time, max_regression_percent)

// Performance test fixtures
class PerformanceTest : public ::testing::Test {
protected:
    void SetUp() override {
        metrics_.reset();
    }

    void TearDown() override {
        if (metrics_.measurement_count() > 0) {
            std::cout << "\n=== " << GetTestName() << " PERFORMANCE SUMMARY ===\n";
            std::cout << "Measurements: " << metrics_.measurement_count() << "\n";
            std::cout << "Total time: " << metrics_.total_time() << "ms\n";
            std::cout << "Average time: " << metrics_.average_time() << "ms\n";
            std::cout << "Min time: " << metrics_.min_time() << "ms\n";
            std::cout << "Max time: " << metrics_.max_time() << "ms\n";
            std::cout << "Standard deviation: " << metrics_.standard_deviation() << "ms\n";
            std::cout << "===============================================\n";
        }
    }

    std::string GetTestName() const {
        return ::testing::UnitTest::GetInstance()->current_test_info()->name();
    }

    PerformanceMetrics metrics_;
};

// Reusable performance benchmarks
namespace benchmarks {
    const int DEFAULT_ITERATIONS = 10;
    const int PERFORMANCE_ITERATIONS = 100;
    const int STRESS_TEST_ITERATIONS = 1000;

    // Common performance limits (in milliseconds)
    const double FAST_OPERATION_LIMIT = 1.0;      // 1ms
    const double NORMAL_OPERATION_LIMIT = 10.0;   // 10ms
    const double SLOW_OPERATION_LIMIT = 100.0;    // 100ms
    const double VERY_SLOW_OPERATION_LIMIT = 1000.0; // 1000ms (1 second)
}

} // namespace testing
} // namespace turbo_snail

#endif // TURBOSNAIL_PERFORMANCE_TIMER_HPP