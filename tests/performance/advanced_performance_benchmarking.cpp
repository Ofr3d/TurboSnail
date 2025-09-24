/**
 * @file advanced_performance_benchmarking.cpp
 * @brief Advanced performance benchmarking system for TurboSnail
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <thread>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <numeric>

#include "../../engine/slice_engine.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../output/gcode_generator.hpp"
#include "../../utils/performance_timer.hpp"
#include "../test_helpers/performance_timer.hpp"

using namespace turbo_snail;

namespace {
    class AdvancedPerformanceBenchmarking : public ::testing::Test {
    protected:
        void SetUp() override {
            engine_ = std::make_unique<SliceEngine>();
            loader_ = std::make_unique<MultiFormatLoader>();
            generator_ = std::make_unique<GCodeGenerator>();

            // Initialize test configurations
            setup_test_configurations();
            setup_benchmark_scenarios();
        }

        void TearDown() override {
            engine_.reset();
            loader_.reset();
            generator_.reset();
        }

        void setup_test_configurations() {
            // High-performance configuration
            high_perf_config_.layer_height = 0.1;
            high_perf_config_.nozzle_diameter = 0.4;
            high_perf_config_.print_speed = 120.0;
            high_perf_config_.infill_density = 0.15;
            high_perf_config_.wall_count = 2;
            high_perf_config_.enable_acceleration = true;

            // Quality configuration
            quality_config_.layer_height = 0.05;
            quality_config_.nozzle_diameter = 0.4;
            quality_config_.print_speed = 40.0;
            quality_config_.infill_density = 0.4;
            quality_config_.wall_count = 4;
            high_perf_config_.enable_acceleration = false;

            // Balanced configuration
            balanced_config_.layer_height = 0.2;
            balanced_config_.nozzle_diameter = 0.4;
            balanced_config_.print_speed = 60.0;
            balanced_config_.infill_density = 0.25;
            balanced_config_.wall_count = 3;
            high_perf_config_.enable_acceleration = true;
        }

        void setup_benchmark_scenarios() {
            scenarios_ = {
                {"Small Simple Cube", "cube_10mm", 10.0, 12, 8},
                {"Medium Cube", "cube_50mm", 50.0, 12, 8},
                {"Large Cube", "cube_100mm", 100.0, 12, 8},
                {"Sphere", "sphere_20mm", 20.0, 512, 1024},
                {"Complex Geometry", "complex_30mm", 30.0, 2000, 4000},
                {"Benchy Model", "benchy", 60.0, 50000, 100000},
                {"Large Industrial", "industrial_large", 200.0, 200000, 400000}
            };
        }

        std::shared_ptr<Mesh> create_test_mesh(const BenchmarkScenario& scenario) {
            auto mesh = std::make_shared<Mesh>();

            if (scenario.name.find("cube") != std::string::npos) {
                create_cube_mesh(mesh, scenario.size);
            } else if (scenario.name.find("sphere") != std::string::npos) {
                create_sphere_mesh(mesh, scenario.size, 32);
            } else if (scenario.name.find("complex") != std::string::npos) {
                create_complex_mesh(mesh, scenario.size, scenario.vertices);
            } else {
                // Generate random vertices for simulation
                create_random_mesh(mesh, scenario.vertices, scenario.faces);
            }

            mesh->calculate_normals();
            return mesh;
        }

        void create_cube_mesh(std::shared_ptr<Mesh> mesh, double size) {
            double half = size / 2.0;
            mesh->add_vertex(Vertex(-half, -half, -half));
            mesh->add_vertex(Vertex(half, -half, -half));
            mesh->add_vertex(Vertex(half, half, -half));
            mesh->add_vertex(Vertex(-half, half, -half));
            mesh->add_vertex(Vertex(-half, -half, half));
            mesh->add_vertex(Vertex(half, -half, half));
            mesh->add_vertex(Vertex(half, half, half));
            mesh->add_vertex(Vertex(-half, half, half));

            mesh->add_face(Face(0, 1, 2));
            mesh->add_face(Face(0, 2, 3));
            mesh->add_face(Face(4, 7, 6));
            mesh->add_face(Face(4, 6, 5));
            mesh->add_face(Face(0, 4, 5));
            mesh->add_face(Face(0, 5, 1));
            mesh->add_face(Face(2, 6, 7));
            mesh->add_face(Face(2, 7, 3));
            mesh->add_face(Face(0, 3, 7));
            mesh->add_face(Face(0, 7, 4));
            mesh->add_face(Face(1, 5, 6));
            mesh->add_face(Face(1, 6, 2));
        }

        void create_sphere_mesh(std::shared_ptr<Mesh> mesh, double radius, int segments) {
            for (int i = 0; i <= segments; ++i) {
                double phi = M_PI * i / segments;
                for (int j = 0; j <= segments; ++j) {
                    double theta = 2 * M_PI * j / segments;
                    double x = radius * sin(phi) * cos(theta);
                    double y = radius * sin(phi) * sin(theta);
                    double z = radius * cos(phi);
                    mesh->add_vertex(Vertex(x, y, z));
                }
            }

            for (int i = 0; i < segments; ++i) {
                for (int j = 0; j < segments; ++j) {
                    int a = i * (segments + 1) + j;
                    int b = a + segments + 1;
                    mesh->add_face(Face(a, b, a + 1));
                    mesh->add_face(Face(b, b + 1, a + 1));
                }
            }
        }

        void create_complex_mesh(std::shared_ptr<Mesh> mesh, double size, int vertex_count) {
            // Create a complex organic shape
            for (int i = 0; i < vertex_count; ++i) {
                double theta = 2 * M_PI * i / vertex_count;
                double phi = M_PI * (i % 32) / 32.0;
                double r = size * (0.5 + 0.5 * sin(4 * theta) * cos(3 * phi));

                double x = r * cos(theta) * sin(phi);
                double y = r * sin(theta) * sin(phi);
                double z = r * cos(phi);

                mesh->add_vertex(Vertex(x, y, z));
            }

            // Create faces using triangulation
            for (int i = 0; i < vertex_count - 2; ++i) {
                mesh->add_face(Face(0, i + 1, i + 2));
            }
        }

        void create_random_mesh(std::shared_ptr<Mesh> mesh, int vertex_count, int face_count) {
            // Generate random vertices
            std::srand(42); // Fixed seed for reproducibility
            for (int i = 0; i < vertex_count; ++i) {
                double x = (std::rand() % 20000 - 10000) / 100.0;
                double y = (std::rand() % 20000 - 10000) / 100.0;
                double z = (std::rand() % 20000 - 10000) / 100.0;
                mesh->add_vertex(Vertex(x, y, z));
            }

            // Generate random faces
            for (int i = 0; i < face_count; ++i) {
                int v1 = std::rand() % vertex_count;
                int v2 = std::rand() % vertex_count;
                int v3 = std::rand() % vertex_count;
                mesh->add_face(Face(v1, v2, v3));
            }
        }

        struct BenchmarkScenario {
            std::string name;
            std::string filename;
            double size;
            int vertices;
            int faces;
        };

        struct BenchmarkResult {
            std::string scenario;
            std::string config;
            std::chrono::milliseconds loading_time;
            std::chrono::milliseconds slicing_time;
            std::chrono::milliseconds gcode_time;
            std::chrono::milliseconds total_time;
            size_t memory_usage_mb;
            size_t gcode_length;
            size_t layer_count;
            bool success;
            std::string notes;
        };

        std::unique_ptr<SliceEngine> engine_;
        std::unique_ptr<MultiFormatLoader> loader_;
        std::unique_ptr<GCodeGenerator> generator_;

        SliceConfig high_perf_config_;
        SliceConfig quality_config_;
        SliceConfig balanced_config_;

        std::vector<BenchmarkScenario> scenarios_;
        std::vector<BenchmarkResult> results_;
    };

    // Comprehensive performance benchmarking test
    TEST_F(AdvancedPerformanceBenchmarking, ComprehensivePerformanceBenchmark) {
        std::cout << "\n=== COMPREHENSIVE PERFORMANCE BENCHMARK ===\n";
        std::cout << std::left << std::setw(25) << "Scenario"
                  << std::setw(15) << "Config"
                  << std::setw(12) << "Load(ms)"
                  << std::setw(12) << "Slice(ms)"
                  << std::setw(12) << "G-code(ms)"
                  << std::setw(12) << "Total(ms)"
                  << std::setw(10) << "Memory(MB)"
                  << std::setw(12) << "G-code(len)"
                  << std::setw(8) << "Layers"
                  << std::setw(8) << "Success"
                  << "\n";
        std::cout << std::string(130, '-') << "\n";

        for (const auto& scenario : scenarios_) {
            // Test with different configurations
            std::vector<std::pair<SliceConfig, std::string>> configs = {
                {high_perf_config_, "High Perf"},
                {quality_config_, "Quality"},
                {balanced_config_, "Balanced"}
            };

            for (const auto& [config, config_name] : configs) {
                BenchmarkResult result;
                result.scenario = scenario.name;
                result.config = config_name;

                try {
                    // Memory baseline
                    size_t initial_memory = get_current_memory_usage();

                    // Loading benchmark
                    PerformanceTimer load_timer;
                    load_timer.start();

                    auto mesh = create_test_mesh(scenario);
                    ASSERT_NE(mesh, nullptr);

                    load_timer.stop();
                    result.loading_time = load_timer.get_duration();

                    // Slicing benchmark
                    PerformanceTimer slice_timer;
                    slice_timer.start();

                    auto slice_result = engine_->slice_mesh(mesh, config);
                    ASSERT_NE(slice_result, nullptr);

                    slice_timer.stop();
                    result.slicing_time = slice_timer.get_duration();

                    // G-code generation benchmark
                    PerformanceTimer gcode_timer;
                    gcode_timer.start();

                    std::string gcode = generator_->generate_gcode(mesh, config);

                    gcode_timer.stop();
                    result.gcode_time = gcode_timer.get_duration();

                    // Collect results
                    result.total_time = result.loading_time + result.slicing_time + result.gcode_time;
                    result.memory_usage_mb = (get_current_memory_usage() - initial_memory) / (1024 * 1024);
                    result.gcode_length = gcode.length();
                    result.layer_count = slice_result->get_layer_count();
                    result.success = true;

                    results_.push_back(result);

                    // Print results
                    std::cout << std::left << std::setw(25) << scenario.name
                              << std::setw(15) << config_name
                              << std::setw(12) << result.loading_time.count()
                              << std::setw(12) << result.slicing_time.count()
                              << std::setw(12) << result.gcode_time.count()
                              << std::setw(12) << result.total_time.count()
                              << std::setw(10) << result.memory_usage_mb
                              << std::setw(12) << result.gcode_length
                              << std::setw(8) << result.layer_count
                              << std::setw(8) << (result.success ? "✓" : "✗")
                              << "\n";

                    // Performance assertions
                    if (scenario.name.find("Small") != std::string::npos) {
                        EXPECT_LT(result.total_time, std::chrono::milliseconds(1000));
                    } else if (scenario.name.find("Medium") != std::string::npos) {
                        EXPECT_LT(result.total_time, std::chrono::milliseconds(5000));
                    } else if (scenario.name.find("Large") != std::string::npos) {
                        EXPECT_LT(result.total_time, std::chrono::milliseconds(30000));
                    }

                } catch (const std::exception& e) {
                    result.success = false;
                    result.notes = e.what();
                    results_.push_back(result);

                    std::cout << std::left << std::setw(25) << scenario.name
                              << std::setw(15) << config_name
                              << std::setw(12) << "ERROR"
                              << std::setw(12) << "ERROR"
                              << std::setw(12) << "ERROR"
                              << std::setw(12) << "ERROR"
                              << std::setw(10) << "ERROR"
                              << std::setw(12) << "ERROR"
                              << std::setw(8) << "✗"
                              << "\n";
                }
            }
        }

        std::cout << std::string(130, '=') << "\n";

        // Generate performance report
        generate_performance_report();
    }

    // Memory usage profiling
    TEST_F(AdvancedPerformanceBenchmarking, MemoryUsageProfiling) {
        std::cout << "\n=== MEMORY USAGE PROFILING ===\n";

        std::vector<size_t> memory_peaks;

        for (const auto& scenario : scenarios_) {
            if (scenario.name.find("Large") == std::string::npos) continue; // Skip very large models

            size_t baseline_memory = get_current_memory_usage();

            auto mesh = create_test_mesh(scenario);
            size_t mesh_memory = get_current_memory_usage() - baseline_memory;

            auto slice_result = engine_->slice_mesh(mesh, balanced_config_);
            size_t slice_memory = get_current_memory_usage() - baseline_memory - mesh_memory;

            std::string gcode = generator_->generate_gcode(mesh, balanced_config_);
            size_t total_memory = get_current_memory_usage() - baseline_memory;

            memory_peaks.push_back(total_memory);

            std::cout << std::left << std::setw(20) << scenario.name
                      << std::setw(15) << "Mesh: " << std::setw(8) << mesh_memory / 1024 << "KB"
                      << std::setw(15) << "Slice: " << std::setw(8) << slice_memory / 1024 << "KB"
                      << std::setw(15) << "Total: " << std::setw(8) << total_memory / 1024 << "KB"
                      << "\n";

            // Memory efficiency assertions
            EXPECT_LT(total_memory, 100 * 1024 * 1024); // Less than 100MB for medium models
        }

        // Memory leak detection
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        size_t final_memory = get_current_memory_usage();
        size_t memory_leak = final_memory - memory_peaks.back();

        std::cout << "Memory leak check: " << memory_leak / 1024 << "KB\n";
        EXPECT_LT(memory_leak, 10 * 1024 * 1024); // Less than 10MB leak
    }

    // Multi-threading performance test
    TEST_F(AdvancedPerformanceBenchmarking, MultiThreadingPerformance) {
        std::cout << "\n=== MULTI-THREADING PERFORMANCE ===\n";

        const int thread_counts[] = {1, 2, 4, 8};
        std::vector<std::chrono::milliseconds> thread_times;

        for (int thread_count : thread_counts) {
            PerformanceTimer timer;
            timer.start();

            std::vector<std::thread> threads;
            std::vector<bool> results(thread_count);

            auto worker = [&](int thread_id) {
                try {
                    auto mesh = create_test_mesh(scenarios_[3]); // Use medium sphere
                    auto slice_result = engine_->slice_mesh(mesh, balanced_config_);
                    results[thread_id] = (slice_result != nullptr);
                } catch (...) {
                    results[thread_id] = false;
                }
            };

            // Start threads
            for (int i = 0; i < thread_count; ++i) {
                threads.emplace_back(worker, i);
            }

            // Wait for completion
            for (auto& thread : threads) {
                thread.join();
            }

            timer.stop();
            thread_times.push_back(timer.get_duration());

            bool all_success = std::all_of(results.begin(), results.end(), [](bool v) { return v; });

            std::cout << "Threads: " << std::setw(2) << thread_count
                      << " Time: " << std::setw(6) << timer.get_duration().count() << "ms"
                      << " Success: " << (all_success ? "✓" : "✗")
                      << "\n";

            EXPECT_TRUE(all_success);
        }

        // Check for scaling efficiency
        if (thread_times.size() >= 2) {
            double speedup = static_cast<double>(thread_times[0].count()) / thread_times[1].count();
            std::cout << "2-thread speedup: " << std::fixed << std::setprecision(2) << speedup << "x\n";
            EXPECT_GT(speedup, 1.5); // Should have at least 1.5x speedup with 2 threads
        }
    }

    // Algorithm efficiency comparison
    TEST_F(AdvancedPerformanceBenchmarking, AlgorithmEfficiencyComparison) {
        std::cout << "\n=== ALGORITHM EFFICIENCY COMPARISON ===\n";

        auto mesh = create_test_mesh(scenarios_[4]); // Use complex geometry

        std::vector<std::pair<std::string, std::function<std::shared_ptr<SliceResult>()>>> algorithms = {
            {"Standard Slicing", [&]() { return engine_->slice_mesh(mesh, balanced_config_); }},
            {"Optimized Slicing", [&]() { return engine_->slice_mesh_optimized(mesh, balanced_config_); }},
            {"GPU Accelerated", [&]() { return engine_->slice_mesh_gpu(mesh, balanced_config_); }}
        };

        for (const auto& [name, algorithm] : algorithms) {
            try {
                PerformanceTimer timer;
                timer.start();

                auto result = algorithm();
                timer.stop();

                if (result) {
                    std::cout << std::left << std::setw(20) << name
                              << "Time: " << std::setw(8) << timer.get_duration().count() << "ms"
                              << "Layers: " << std::setw(6) << result->get_layer_count()
                              << "Success: ✓\n";
                } else {
                    std::cout << std::left << std::setw(20) << name
                              << "Time: " << std::setw(8) << "N/A"
                              << "Layers: " << std::setw(6) << "N/A"
                              << "Success: ✗\n";
                }
            } catch (const std::exception& e) {
                std::cout << std::left << std::setw(20) << name
                          << "Error: " << e.what() << "\n";
            }
        }
    }

    // Scalability analysis
    TEST_F(AdvancedPerformanceBenchmarking, ScalabilityAnalysis) {
        std::cout << "\n=== SCALABILITY ANALYSIS ===\n";

        std::vector<int> vertex_counts = {100, 1000, 10000, 50000, 100000};
        std::vector<std::chrono::milliseconds> scaling_times;

        for (int vertex_count : vertex_counts) {
            BenchmarkScenario scaled_scenario = {"Scaled", "scaled", 50.0, vertex_count, vertex_count * 2};

            try {
                PerformanceTimer timer;
                timer.start();

                auto mesh = create_test_mesh(scaled_scenario);
                auto result = engine_->slice_mesh(mesh, balanced_config_);

                timer.stop();
                scaling_times.push_back(timer.get_duration());

                std::cout << "Vertices: " << std::setw(7) << vertex_count
                          << " Time: " << std::setw(8) << timer.get_duration().count() << "ms"
                          << " Success: ✓\n";

                EXPECT_NE(result, nullptr);
            } catch (const std::exception& e) {
                std::cout << "Vertices: " << std::setw(7) << vertex_count
                          << " Error: " << e.what() << "\n";
                scaling_times.push_back(std::chrono::milliseconds(-1));
            }
        }

        // Analyze scaling behavior
        if (scaling_times.size() >= 3) {
            std::cout << "\nScaling Analysis:\n";
            for (size_t i = 1; i < scaling_times.size(); ++i) {
                if (scaling_times[i].count() > 0 && scaling_times[i-1].count() > 0) {
                    double ratio = static_cast<double>(scaling_times[i].count()) / scaling_times[i-1].count();
                    double vertex_ratio = static_cast<double>(vertex_counts[i]) / vertex_counts[i-1];
                    double efficiency = ratio / vertex_ratio;

                    std::cout << vertex_counts[i-1] << "→" << vertex_counts[i] << " vertices: "
                              << std::fixed << std::setprecision(2) << ratio << "x time, "
                              << efficiency << "x efficiency\n";

                    // Efficiency should be reasonable (not too bad)
                    EXPECT_LT(efficiency, 3.0); // Shouldn't be more than 3x worse than linear
                }
            }
        }
    }

    // Stress testing
    TEST_F(AdvancedPerformanceBenchmarking, StressTesting) {
        std::cout << "\n=== STRESS TESTING ===\n";

        // Test with extremely large models
        std::vector<int> stress_sizes = {100000, 500000, 1000000};

        for (int size : stress_sizes) {
            std::cout << "Testing with " << size << " vertices...\n";

            try {
                PerformanceTimer timer;
                timer.start();

                BenchmarkScenario stress_scenario = {"Stress", "stress", 100.0, size, size * 2};
                auto mesh = create_test_mesh(stress_scenario);

                timer.stop();
                auto mesh_creation_time = timer.get_duration();

                std::cout << "  Mesh creation: " << mesh_creation_time.count() << "ms\n";

                timer.start();
                auto result = engine_->slice_mesh(mesh, balanced_config_);
                timer.stop();

                auto slicing_time = timer.get_duration();

                if (result) {
                    std::cout << "  Slicing: " << slicing_time.count() << "ms (SUCCESS)\n";
                    std::cout << "  Total: " << (mesh_creation_time + slicing_time).count() << "ms\n";

                    // Should complete within reasonable time (30 seconds for stress tests)
                    EXPECT_LT(mesh_creation_time + slicing_time, std::chrono::milliseconds(30000));
                } else {
                    std::cout << "  Slicing: FAILED\n";
                    // For stress tests, failure is acceptable for very large models
                    if (size < 500000) {
                        EXPECT_NE(result, nullptr);
                    }
                }

            } catch (const std::bad_alloc&) {
                std::cout << "  Memory allocation failed (expected for very large models)\n";
                if (size < 500000) {
                    FAIL() << "Unexpected memory allocation failure for " << size << " vertices";
                }
            } catch (const std::exception& e) {
                std::cout << "  Error: " << e.what() << "\n";
                if (size < 500000) {
                    FAIL() << "Unexpected error for " << size << " vertices: " << e.what();
                }
            }
        }
    }

    // Helper functions
    void generate_performance_report() {
        std::ofstream report_file("performance_benchmark_report.md");
        if (!report_file.is_open()) {
            return;
        }

        report_file << "# TurboSnail Performance Benchmark Report\n\n";
        report_file << "Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";

        // Summary statistics
        if (!results_.empty()) {
            std::chrono::milliseconds total_time(0);
            size_t total_tests = results_.size();
            size_t successful_tests = 0;

            for (const auto& result : results_) {
                total_time += result.total_time;
                if (result.success) successful_tests++;
            }

            double avg_time = static_cast<double>(total_time.count()) / total_tests;
            double success_rate = (successful_tests * 100.0) / total_tests;

            report_file << "## Summary\n\n";
            report_file << "- Total Tests: " << total_tests << "\n";
            report_file << "- Successful Tests: " << successful_tests << " (" << std::fixed << std::setprecision(1) << success_rate << "%)\n";
            report_file << "- Average Execution Time: " << std::fixed << std::setprecision(2) << avg_time << "ms\n";
            report_file << "- Total Execution Time: " << total_time.count() << "ms\n\n";
        }

        // Detailed results table
        report_file << "## Detailed Results\n\n";
        report_file << "| Scenario | Config | Load (ms) | Slice (ms) | G-code (ms) | Total (ms) | Memory (MB) | G-code Length | Layers | Success |\n";
        report_file << "|----------|--------|-----------|------------|-------------|-----------|-------------|---------------|---------|---------|\n";

        for (const auto& result : results_) {
            report_file << "| " << result.scenario
                       << " | " << result.config
                       << " | " << result.loading_time.count()
                       << " | " << result.slicing_time.count()
                       << " | " << result.gcode_time.count()
                       << " | " << result.total_time.count()
                       << " | " << result.memory_usage_mb
                       << " | " << result.gcode_length
                       << " | " << result.layer_count
                       << " | " << (result.success ? "✓" : "✗")
                       << " |\n";
        }

        // Performance recommendations
        report_file << "\n## Performance Recommendations\n\n";

        // Analyze bottlenecks
        auto max_loading = std::max_element(results_.begin(), results_.end(),
            [](const BenchmarkResult& a, const BenchmarkResult& b) {
                return a.loading_time < b.loading_time;
            });

        auto max_slicing = std::max_element(results_.begin(), results_.end(),
            [](const BenchmarkResult& a, const BenchmarkResult& b) {
                return a.slicing_time < b.slicing_time;
            });

        if (max_loading != results_.end() && max_loading->loading_time.count() > 1000) {
            report_file << "- **Loading Performance**: Some models take over 1 second to load. Consider optimizing mesh parsing.\n";
        }

        if (max_slicing != results_.end() && max_slicing->slicing_time.count() > 5000) {
            report_file << "- **Slicing Performance**: Complex models take over 5 seconds to slice. Consider algorithmic optimizations.\n";
        }

        // Memory usage analysis
        auto max_memory = std::max_element(results_.begin(), results_.end(),
            [](const BenchmarkResult& a, const BenchmarkResult& b) {
                return a.memory_usage_mb < b.memory_usage_mb;
            });

        if (max_memory != results_.end() && max_memory->memory_usage_mb > 100) {
            report_file << "- **Memory Usage**: High memory consumption detected. Consider memory pool optimizations.\n";
        }

        report_file << "\n---\n*Report generated by TurboSnail Advanced Performance Benchmarking System*\n";
        report_file.close();

        std::cout << "Performance report saved to: performance_benchmark_report.md\n";
    }

    size_t get_current_memory_usage() {
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            return pmc.WorkingSetSize;
        }
        return 0;
    }

} // anonymous namespace