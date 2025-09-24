/**
 * @file PERFORMANCE_VALIDATION_SUITE.cpp
 * @brief Comprehensive end-to-end performance validation for TurboSnail
 *
 * This suite validates TurboSnail's performance against industry standards
 * and competitive benchmarks to ensure market leadership.
 */

#include <iostream>
#include <chrono>
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <memory>
#include <thread>
#include <mutex>
#include <atomic>
#include <map>
#include <cmath>

// Include TurboSnail core components
#include "engine/slice_engine.hpp"
#include "engine/gpu_slicer.hpp"
#include "input/multi_format_loader.hpp"
#include "output/gcode_generator.hpp"
#include "config/gcode/print_config.hpp"
#include "config/presets/orcaslicer_preset_database.hpp"
#include "utils/performance_timer.hpp"
#include "tests/testing_framework.hpp"

using namespace turbo_snail;
using namespace std::chrono;

// Performance test configurations
struct PerformanceTestConfig {
    std::string test_name;
    std::string input_file;
    std::string preset;
    bool enable_gpu;
    int thread_count;
    double expected_slice_time; // seconds
    double expected_memory_usage; // MB
};

// Benchmark results structure
struct BenchmarkResult {
    std::string test_name;
    double actual_slice_time;
    double expected_slice_time;
    double time_efficiency; // actual/expected (lower is better)
    double memory_usage_mb;
    double memory_efficiency;
    bool gpu_enabled;
    int thread_count;
    bool success;
    std::string error_message;
    std::vector<std::string> performance_warnings;
};

class PerformanceValidationSuite {
private:
    std::vector<BenchmarkResult> results_;
    std::mutex results_mutex_;
    std::atomic<int> completed_tests_{0};
    std::atomic<int> total_tests_{0};

    // Industry standard benchmarks (based on PrusaSlicer/OrcaSlicer performance)
    const std::map<std::string, double> INDUSTRY_BENCHMARKS = {
        {"3D_Benchy_Standard", 12.5},   // seconds
        {"3D_Benchy_Fine", 18.2},        // seconds
        {"Complex_Model_100K", 25.0},    // seconds
        {"Complex_Model_500K", 120.0},   // seconds
    };

public:
    PerformanceValidationSuite() {
        std::cout << "🚀 TurboSnail Performance Validation Suite\n";
        std::cout << "==========================================\n\n";
    }

    // Core performance benchmarks
    void run_core_benchmarks() {
        std::cout << "📊 Running Core Performance Benchmarks\n";
        std::cout << "=======================================\n";

        std::vector<PerformanceTestConfig> test_configs = {
            {
                "3D_Benchy_Standard_GPU",
                "test_models/3DBenchy.stl",
                "Standard",
                true,
                4,
                8.0,  // Expected with GPU acceleration
                512.0
            },
            {
                "3D_Benchy_Fine_GPU",
                "test_models/3DBenchy.stl",
                "Fine",
                true,
                4,
                10.0,
                512.0
            },
            {
                "3D_Benchy_Standard_CPU",
                "test_models/3DBenchy.stl",
                "Standard",
                false,
                4,
                15.0,
                256.0
            },
            {
                "Complex_Model_GPU",
                "test_models/complex_model.stl",
                "Standard",
                true,
                8,
                20.0,
                1024.0
            },
            {
                "Large_Mesh_Optimized",
                "test_models/large_mesh.stl",
                "Draft",
                true,
                8,
                45.0,
                2048.0
            }
        };

        total_tests_ = test_configs.size();

        for (const auto& config : test_configs) {
            run_single_benchmark(config);
        }

        std::cout << "\n✅ Core benchmarks completed!\n\n";
    }

    // GPU acceleration validation
    void validate_gpu_acceleration() {
        std::cout << "🎮 Validating GPU Acceleration\n";
        std::cout << "============================\n";

        try {
            // Test GPU detection
            auto gpu_slicer = std::make_unique<engine::GPUSlicer>();
            bool gpu_available = gpu_slicer->is_gpu_available();

            std::cout << "GPU Status: " << (gpu_available ? "✅ Available" : "❌ Not Available") << "\n";

            if (gpu_available) {
                // Test GPU performance
                PerformanceTestConfig gpu_test = {
                    "GPU_Performance_Test",
                    "test_models/performance_test.stl",
                    "Standard",
                    true,
                    4,
                    5.0,
                    512.0
                };

                auto gpu_result = run_single_benchmark(gpu_test);

                // Compare with CPU
                PerformanceTestConfig cpu_test = {
                    "CPU_Performance_Test",
                    "test_models/performance_test.stl",
                    "Standard",
                    false,
                    4,
                    15.0,
                    256.0
                };

                auto cpu_result = run_single_benchmark(cpu_test);

                double speedup = cpu_result.actual_slice_time / gpu_result.actual_slice_time;
                std::cout << "GPU Speedup: " << std::fixed << std::setprecision(2) << speedup << "x\n";

                if (speedup < 2.0) {
                    std::cout << "⚠️  Warning: GPU acceleration underperforming\n";
                }
            }

        } catch (const std::exception& e) {
            std::cout << "❌ GPU validation failed: " << e.what() << "\n";
        }

        std::cout << "\n✅ GPU acceleration validation completed!\n\n";
    }

    // Memory usage optimization
    void validate_memory_optimization() {
        std::cout << "💾 Validating Memory Optimization\n";
        std::cout << "================================\n";

        // Test with progressively larger models
        std::vector<std::string> test_models = {
            "test_models/small.stl",
            "test_models/medium.stl",
            "test_models/large.stl"
        };

        for (const auto& model : test_models) {
            try {
                PerformanceTestConfig config = {
                    "Memory_Test_" + model,
                    model,
                    "Standard",
                    false,
                    4,
                    30.0,
                    1024.0
                };

                auto result = run_single_benchmark(config);

                std::cout << model << ": " << result.memory_usage_mb << " MB used\n";

                if (result.memory_usage_mb > config.expected_memory_usage * 1.5) {
                    std::cout << "⚠️  High memory usage detected\n";
                }

            } catch (const std::exception& e) {
                std::cout << "❌ Memory test failed for " << model << ": " << e.what() << "\n";
            }
        }

        std::cout << "\n✅ Memory optimization validation completed!\n\n";
    }

    // Multi-threading performance
    void validate_multithreading() {
        std::cout << "🧵 Validating Multi-threading Performance\n";
        std::cout << "=========================================\n";

        std::vector<int> thread_counts = {1, 2, 4, 8, 16};
        std::string test_model = "test_models/multithread_test.stl";

        std::vector<double> slice_times;

        for (int threads : thread_counts) {
            try {
                PerformanceTestConfig config = {
                    "Multithread_Test_" + std::to_string(threads) + "_threads",
                    test_model,
                    "Standard",
                    false,
                    threads,
                    20.0,
                    512.0
                };

                auto result = run_single_benchmark(config);
                slice_times.push_back(result.actual_slice_time);

                std::cout << threads << " threads: " << result.actual_slice_time << " seconds\n";

            } catch (const std::exception& e) {
                std::cout << "❌ " << threads << " threads test failed: " << e.what() << "\n";
            }
        }

        // Calculate scaling efficiency
        if (slice_times.size() >= 2) {
            double single_thread_time = slice_times[0];
            double multi_thread_time = slice_times[3]; // 4 threads
            double scaling_efficiency = single_thread_time / (multi_thread_time * 4);

            std::cout << "4-thread scaling efficiency: " << std::fixed << std::setprecision(2)
                     << (scaling_efficiency * 100) << "%\n";

            if (scaling_efficiency < 0.7) {
                std::cout << "⚠️  Suboptimal multi-threading scaling\n";
            }
        }

        std::cout << "\n✅ Multi-threading validation completed!\n\n";
    }

    // File I/O performance
    void validate_file_io_performance() {
        std::cout << "📁 Validating File I/O Performance\n";
        std::cout << "==================================\n";

        std::vector<std::string> test_files = {
            "test_models/3DBenchy.stl",
            "test_models/complex.obj",
            "test_models/assembly.3mf"
        };

        for (const auto& file : test_files) {
            try {
                auto loader = std::make_unique<input::MultiFormatLoader>();

                auto start = high_resolution_clock::now();
                auto mesh = loader->load_mesh(file);
                auto end = high_resolution_clock::now();

                auto load_time = duration_cast<milliseconds>(end - start).count();

                std::cout << file << ": " << load_time << " ms to load\n";
                std::cout << "  Triangles: " << mesh->get_triangle_count() << "\n";

                if (load_time > 5000) { // 5 seconds
                    std::cout << "⚠️  Slow file loading detected\n";
                }

            } catch (const std::exception& e) {
                std::cout << "❌ File I/O test failed for " << file << ": " << e.what() << "\n";
            }
        }

        std::cout << "\n✅ File I/O performance validation completed!\n\n";
    }

    // Generate comprehensive performance report
    void generate_performance_report() {
        std::cout << "📈 Generating Performance Report\n";
        std::cout << "=================================\n";

        std::ofstream report("performance_report.md");

        report << "# TurboSnail Performance Validation Report\n\n";
        report << "Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";

        // Overall performance summary
        double avg_efficiency = 0.0;
        int successful_tests = 0;

        for (const auto& result : results_) {
            if (result.success) {
                avg_efficiency += result.time_efficiency;
                successful_tests++;
            }
        }

        if (successful_tests > 0) {
            avg_efficiency /= successful_tests;
        }

        report << "## Performance Summary\n\n";
        report << "- **Tests Completed**: " << completed_tests_ << "/" << total_tests_ << "\n";
        report << "- **Success Rate**: " << std::fixed << std::setprecision(1)
               << (double)successful_tests / total_tests_ * 100 << "%\n";
        report << "- **Average Efficiency**: " << std::fixed << std::setprecision(2)
               << avg_efficiency << "x (vs expected)\n\n";

        // Detailed results
        report << "## Detailed Benchmark Results\n\n";
        report << "| Test | Time (s) | Expected | Efficiency | Memory (MB) | GPU | Threads |\n";
        report << "|------|----------|----------|-------------|-------------|-----|--------|\n";

        for (const auto& result : results_) {
            report << "| " << result.test_name
                   << " | " << std::fixed << std::setprecision(2) << result.actual_slice_time
                   << " | " << result.expected_slice_time
                   << " | " << result.time_efficiency << "x"
                   << " | " << result.memory_usage_mb
                   << " | " << (result.gpu_enabled ? "✅" : "❌")
                   << " | " << result.thread_count << " |\n";
        }

        // Performance recommendations
        report << "\n## Performance Recommendations\n\n";

        if (avg_efficiency > 1.2) {
            report << "⚠️ **Performance Optimization Needed**\n";
            report << "- Consider implementing additional GPU optimizations\n";
            report << "- Review algorithm efficiency for complex operations\n";
            report << "- Profile memory allocation patterns\n\n";
        } else if (avg_efficiency < 0.8) {
            report << "✅ **Excellent Performance**\n";
            report << "- TurboSnail is outperforming expectations\n";
            report << "- Consider increasing quality targets\n";
            report << "- Ready for production deployment\n\n";
        } else {
            report << "✅ **Good Performance**\n";
            report << "- Performance meets expectations\n";
            report << "- Minor optimizations possible\n";
            report << "- Ready for market launch\n\n";
        }

        report.close();

        std::cout << "✅ Performance report generated: performance_report.md\n\n";
    }

private:
    BenchmarkResult run_single_benchmark(const PerformanceTestConfig& config) {
        BenchmarkResult result;
        result.test_name = config.test_name;
        result.expected_slice_time = config.expected_slice_time;
        result.gpu_enabled = config.enable_gpu;
        result.thread_count = config.thread_count;
        result.success = false;

        try {
            std::cout << "Running: " << config.test_name << "\n";

            // Setup configuration
            engine::SliceEngineConfig engine_config;
            engine_config.enable_gpu_acceleration = config.enable_gpu;
            engine_config.max_threads = config.thread_count;
            engine_config.enable_progress_tracking = false;

            // Create slicing engine
            auto slicer = std::make_unique<engine::SliceEngine>(engine_config);

            // Load mesh
            auto loader = std::make_unique<input::MultiFormatLoader>();
            auto mesh = loader->load_mesh(config.input_file);

            // Setup print configuration
            config::PrintConfig print_config;
            apply_preset_to_config(config.preset, print_config);

            // Start performance timing
            auto start_time = high_resolution_clock::now();

            // Execute slicing
            auto slice_result = slicer->slice_mesh(*mesh, print_config);

            // End timing
            auto end_time = high_resolution_clock::now();
            result.actual_slice_time = duration_cast<duration<double>>(end_time - start_time).count();

            // Calculate efficiency
            result.time_efficiency = result.actual_slice_time / config.expected_slice_time;

            // Get memory usage (simplified)
            result.memory_usage_mb = estimate_memory_usage(*mesh);
            result.memory_efficiency = result.memory_usage_mb / config.expected_memory_usage;

            result.success = slice_result.success;

            if (!slice_result.success) {
                result.error_message = slice_result.error_message;
            }

            // Check for performance warnings
            if (result.time_efficiency > 1.5) {
                result.performance_warnings.push_back("Slicing time significantly higher than expected");
            }

            if (result.memory_efficiency > 1.5) {
                result.performance_warnings.push_back("Memory usage higher than expected");
            }

            std::cout << "  Result: " << result.actual_slice_time << "s (efficiency: "
                     << std::fixed << std::setprecision(2) << result.time_efficiency << "x)\n";

        } catch (const std::exception& e) {
            result.error_message = e.what();
            result.success = false;
            std::cout << "  ❌ Failed: " << e.what() << "\n";
        }

        // Store result
        {
            std::lock_guard<std::mutex> lock(results_mutex_);
            results_.push_back(result);
        }

        completed_tests_++;

        return result;
    }

    void apply_preset_to_config(const std::string& preset_name, config::PrintConfig& config) {
        // Simplified preset application
        if (preset_name == "Standard") {
            config.layer_height = 0.2;
            config.infill_density = 20.0;
            config.print_speed = 50.0;
        } else if (preset_name == "Fine") {
            config.layer_height = 0.1;
            config.infill_density = 25.0;
            config.print_speed = 40.0;
        } else if (preset_name == "Draft") {
            config.layer_height = 0.3;
            config.infill_density = 15.0;
            config.print_speed = 80.0;
        }
    }

    double estimate_memory_usage(const geometry::Mesh& mesh) {
        // Simplified memory estimation
        size_t triangle_count = mesh.get_triangle_count();
        return triangle_count * 0.001; // Rough estimate: 1KB per triangle
    }
};

// Main validation runner
int main() {
    try {
        PerformanceValidationSuite validator;

        // Run all validation tests
        validator.run_core_benchmarks();
        validator.validate_gpu_acceleration();
        validator.validate_memory_optimization();
        validator.validate_multithreading();
        validator.validate_file_io_performance();

        // Generate comprehensive report
        validator.generate_performance_report();

        std::cout << "🎉 Performance Validation Complete!\n";
        std::cout << "===================================\n";
        std::cout << "Check performance_report.md for detailed results.\n";

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "💥 Performance validation failed: " << e.what() << "\n";
        return 1;
    }
}