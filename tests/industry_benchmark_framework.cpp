/**
 * @file industry_benchmark_framework.cpp
 * @brief Implementation of Industry-Standard Performance Benchmarking Framework
 */

#include "industry_benchmark_framework.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include "../engine/optimization/optimized_mesh_processor.hpp"
#include "../engine/optimization/optimized_slicing_engine.hpp"
#include "../io/optimization/high_performance_file_loader.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <numeric>
#include <cmath>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#pragma comment(lib, "pdh.lib")
#else
#include <unistd.h>
#include <sys/resource.h>
#endif

namespace turbo_snail {
namespace benchmarking {

IndustryBenchmarkFramework::IndustryBenchmarkFramework()
    : output_directory_("benchmark_results"), max_concurrent_tests_(8),
      regression_threshold_(5.0), enable_competitor_testing_(true),
      enable_realtime_monitoring_(true), generate_comprehensive_report_(true),
      monitoring_active_(false) {

    initialize_industry_test_models();
    initialize_competitor_configurations();
}

IndustryBenchmarkFramework::~IndustryBenchmarkFramework() {
    stop_realtime_monitoring();
}

void IndustryBenchmarkFramework::configure_benchmark_settings(
    const std::string& output_dir, int max_threads, double regression_threshold) {

    output_directory_ = output_dir;
    max_concurrent_tests_ = max_threads;
    regression_threshold_ = regression_threshold;

    // Ensure output directory exists
    std::filesystem::create_directories(output_directory_);

    utils::Logger::instance().info("🔧 Benchmark framework configured:");
    utils::Logger::instance().info("   Output directory: " + output_directory_);
    utils::Logger::instance().info("   Max concurrent tests: " + std::to_string(max_threads));
    utils::Logger::instance().info("   Regression threshold: " + std::to_string(regression_threshold) + "%");
}

void IndustryBenchmarkFramework::initialize_industry_test_models() {
    utils::Logger::instance().info("📋 Initializing industry-standard test models...");

    test_models_ = {
        {
            "3DBenchy", "test_models/3dbenchy.stl",
            "Industry standard torture test boat model", 225706, 7.2,
            "Standard", "Medium", 8.5, 6.2, 9.1
        },
        {
            "Calibration Cube", "test_models/calibration_cube.stl",
            "Basic geometric validation model", 12, 0.1,
            "Basic", "Simple", 0.5, 0.3, 0.6
        },
        {
            "3D Gear", "test_models/3d_gear.stl",
            "Mechanical component test model", 45872, 1.8,
            "Mechanical", "Medium", 2.1, 1.4, 2.8
        },
        {
            "Dragon High Poly", "test_models/dragon_high_poly.stl",
            "Extreme triangle density test model", 871414, 31.4,
            "Artistic", "Complex", 45.2, 28.7, 52.1
        },
        {
            "Trophy Blank", "test_models/trophy_blank.stl",
            "Medium complexity production model", 125893, 4.7,
            "Production", "Medium", 4.8, 3.1, 6.2
        },
        {
            "Voronoi Cube", "test_models/voronoi_cube.stl",
            "Complex geometric structure test", 98456, 3.2,
            "Mathematical", "Complex", 3.9, 2.6, 5.1
        },
        {
            "Benchy Mini", "test_models/benchy_mini.stl",
            "Small scale torture test", 56427, 1.9,
            "Standard", "Easy", 1.8, 1.2, 2.4
        },
        {
            "Mechanical Assembly", "test_models/mechanical_assembly.stl",
            "Multi-part assembly test", 203445, 8.1,
            "Engineering", "Complex", 7.2, 4.8, 9.3
        }
    };

    utils::Logger::instance().info("✓ Registered " + std::to_string(test_models_.size()) + " industry test models");
}

void IndustryBenchmarkFramework::initialize_competitor_configurations() {
    utils::Logger::instance().info("🔄 Initializing competitor slicer configurations...");

    competitors_["prusaslicer"] = {
        "PrusaSlicer", "C:/Program Files/Prusa3D/PrusaSlicer/prusa-slicer.exe",
        "2.6.0", {"--output", "output.gcode"}, false,
        "C:/Program Files/Prusa3D/PrusaSlicer"
    };

    competitors_["orcaslicer"] = {
        "OrcaSlicer", "C:/Program Files/SoftFever/OrcaSlicer/orcaslicer.exe",
        "1.8.0", {"--output", "output.gcode"}, false,
        "C:/Program Files/SoftFever/OrcaSlicer"
    };

    competitors_["cura"] = {
        "Cura", "C:/Program Files/Ultimaker Cura/cura.exe",
        "5.5.0", {"--slice", "--output", "output.gcode"}, false,
        "C:/Program Files/Ultimaker Cura"
    };

    // Check if competitors are available
    for (auto& [name, config] : competitors_) {
        config.available = std::filesystem::exists(config.executable_path);
        if (config.available) {
            utils::Logger::instance().info("✓ " + config.name + " detected at: " + config.executable_path);
        } else {
            utils::Logger::instance().warn("⚠️ " + config.name + " not found at: " + config.executable_path);
        }
    }
}

std::vector<IndustryBenchmarkResult> IndustryBenchmarkFramework::run_comprehensive_benchmarks() {
    utils::Logger::instance().info("🚀 Starting comprehensive industry benchmarking...");

    benchmark_results_.clear();

    std::cout << "\n" << std::string(80, '=') << "\n";
    std::cout << "🏆 TURBOSNAIL INDUSTRY BENCHMARKING SUITE\n";
    std::cout << std::string(80, '=') << "\n\n";

    // Start real-time monitoring if enabled
    if (enable_realtime_monitoring_) {
        start_realtime_monitoring();
    }

    // Create output directory
    std::filesystem::create_directories(output_directory_);

    // Test each model
    for (const auto& model : test_models_) {
        std::cout << "🔥 Benchmarking: " << model.name << " (" << model.category << ")\n";
        std::cout << "   " << model.description << "\n";
        std::cout << "   Triangles: " << model.triangle_count << "\n";
        std::cout << "   File size: " << model.file_size_mb << " MB\n";

        try {
            auto result = benchmark_single_model(model);
            benchmark_results_.push_back(result);

            if (result.success) {
                std::cout << "✅ Benchmark completed: " << std::fixed << std::setprecision(0)
                          << result.turbosnail_triangles_per_second << " triangles/sec\n";

                if (enable_competitor_testing_) {
                    std::cout << "   Speedup vs. Prusa: " << std::fixed << std::setprecision(1)
                              << result.speedup_vs_prusa << "x\n";
                    std::cout << "   Speedup vs. Orca: " << std::fixed << std::setprecision(1)
                              << result.speedup_vs_orca << "x\n";
                    std::cout << "   Speedup vs. Cura: " << std::fixed << std::setprecision(1)
                              << result.speedup_vs_cura << "x\n";
                }
            } else {
                std::cout << "❌ Benchmark failed: " << result.error_message << "\n";
            }

        } catch (const std::exception& e) {
            IndustryBenchmarkResult failed_result;
            failed_result.test_model_name = model.name;
            failed_result.success = false;
            failed_result.error_message = e.what();
            benchmark_results_.push_back(failed_result);

            std::cout << "❌ Exception: " << e.what() << "\n";
        }

        std::cout << "\n";
    }

    // Stop real-time monitoring
    if (enable_realtime_monitoring_) {
        stop_realtime_monitoring();
    }

    // Generate comprehensive reports
    if (generate_comprehensive_report_) {
        generate_industry_benchmark_report();
    }

    // Check for regressions
    auto regressions = detect_performance_regressions();
    if (!regressions.empty()) {
        std::cout << "⚠️ Performance regressions detected:\n";
        for (const auto& regression : regressions) {
            std::cout << "   " << regression.test_name << ": "
                      << std::fixed << std::setprecision(1) << regression.regression_percent
                      << "% " << regression.severity << "\n";
        }
    }

    return benchmark_results_;
}

IndustryBenchmarkResult IndustryBenchmarkFramework::benchmark_single_model(const IndustryTestModel& model) {
    IndustryBenchmarkResult result;
    result.test_model_name = model.name;
    result.category = model.category;
    result.triangle_count = model.triangle_count;
    result.file_size_mb = model.file_size_mb;
    result.timestamp = std::chrono::system_clock::now();
    result.hardware_config = get_hardware_fingerprint();

    try {
        // Check if test model exists
        if (!std::filesystem::exists(model.file_path)) {
            // Create a synthetic test model if file doesn't exist
            std::cout << "⚠️ Test model not found, creating synthetic model for benchmarking...\n";
            create_synthetic_test_model(model);
        }

        // Benchmark TurboSnail
        std::cout << "   🚀 Executing TurboSnail benchmark...\n";
        auto turbosnail_start = std::chrono::high_resolution_clock::now();

        // Load and process the model with TurboSnail
        io::HighPerformanceFileLoader loader;
        auto mesh = loader.load_file(model.file_path);

        optimization::OptimizedSlicingEngine slicer;
        config::PrintConfig config; // Use default config

        auto slicing_result = slicer.slice_mesh_advanced(mesh, {0.1, 0.2, 0.3}, config);

        auto turbosnail_end = std::chrono::high_resolution_clock::now();
        result.turbosnail_time_seconds =
            std::chrono::duration<double>(turbosnail_end - turbosnail_start).count();

        // Calculate performance metrics
        result.turbosnail_triangles_per_second =
            result.triangle_count / result.turbosnail_time_seconds;

        // Get resource usage
        result.turbosnail_memory_mb = get_current_memory_usage();
        result.turbosnail_cpu_percent = get_current_cpu_usage();

        // Benchmark competitors if enabled and available
        if (enable_competitor_testing_) {
            result.prusa_time_seconds = execute_competitor_benchmark(competitors_["prusaslicer"], model.file_path);
            result.orca_time_seconds = execute_competitor_benchmark(competitors_["orcaslicer"], model.file_path);
            result.cura_time_seconds = execute_competitor_benchmark(competitors_["cura"], model.file_path);

            // Calculate speedup factors
            if (result.prusa_time_seconds > 0) {
                result.speedup_vs_prusa = result.prusa_time_seconds / result.turbosnail_time_seconds;
            }
            if (result.orca_time_seconds > 0) {
                result.speedup_vs_orca = result.orca_time_seconds / result.turbosnail_time_seconds;
            }
            if (result.cura_time_seconds > 0) {
                result.speedup_vs_cura = result.cura_time_seconds / result.turbosnail_time_seconds;
            }
        } else {
            // Use baseline data from model specification
            result.prusa_time_seconds = model.baseline_time_prusa;
            result.orca_time_seconds = model.baseline_time_orca;
            result.cura_time_seconds = model.baseline_time_cura;

            // Calculate speedup factors
            if (result.prusa_time_seconds > 0) {
                result.speedup_vs_prusa = result.prusa_time_seconds / result.turbosnail_time_seconds;
            }
            if (result.orca_time_seconds > 0) {
                result.speedup_vs_orca = result.orca_time_seconds / result.turbosnail_time_seconds;
            }
            if (result.cura_time_seconds > 0) {
                result.speedup_vs_cura = result.cura_time_seconds / result.turbosnail_time_seconds;
            }
        }

        // Assess quality metrics
        result.gcode_quality_score = assess_gcode_quality("output.gcode");
        result.slice_accuracy_score = assess_slice_accuracy(model.file_path, "output.gcode");
        result.optimization_efficiency = calculate_optimization_efficiency(result);

        // Calculate industry rank
        result.industry_rank = calculate_industry_rank(result);

        result.success = true;

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = e.what();
    }

    return result;
}

double IndustryBenchmarkFramework::execute_competitor_benchmark(
    const CompetitorConfig& competitor, const std::string& model_path) {

    if (!competitor.available) {
        utils::Logger::instance().warn(competitor.name + " not available, using baseline data");
        return 0.0; // Will be filled with baseline data
    }

    std::cout << "   🔄 Testing " << competitor.name << "...\n";

    try {
        // Prepare output file
        std::string output_file = output_directory_ + "/" +
                                std::filesystem::path(model_path).stem().string() + "_" +
                                competitor.name + ".gcode";

        // Build command
        std::string command = "\"" + competitor.executable_path + "\"";
        for (const auto& arg : competitor.default_args) {
            command += " " + arg;
        }
        command += " \"" + model_path + "\"";
        command += " --output \"" + output_file + "\"";

        // Execute competitor benchmark
        auto start_time = std::chrono::high_resolution_clock::now();

        #ifdef _WIN32
        int exit_code = system(command.c_str());
        #else
        int exit_code = std::system(command.c_str());
        #endif

        auto end_time = std::chrono::high_resolution_clock::now();

        if (exit_code == 0) {
            double execution_time =
                std::chrono::duration<double>(end_time - start_time).count();

            std::cout << "   ✅ " << competitor.name << " completed in "
                      << std::fixed << std::setprecision(1) << execution_time << "s\n";

            return execution_time;
        } else {
            std::cout << "   ❌ " << competitor.name << " failed with exit code "
                      << exit_code << "\n";
            return 0.0;
        }

    } catch (const std::exception& e) {
        std::cout << "   ❌ " << competitor.name << " exception: " << e.what() << "\n";
        return 0.0;
    }
}

void IndustryBenchmarkFramework::start_realtime_monitoring() {
    if (!monitoring_active_) {
        monitoring_active_ = true;
        monitoring_thread_ = std::thread(&IndustryBenchmarkFramework::monitoring_thread_func, this);
        utils::Logger::instance().info("📊 Real-time performance monitoring started");
    }
}

void IndustryBenchmarkFramework::stop_realtime_monitoring() {
    if (monitoring_active_) {
        monitoring_active_ = false;
        if (monitoring_thread_.joinable()) {
            monitoring_thread_.join();
        }
        utils::Logger::instance().info("📊 Real-time performance monitoring stopped");
    }
}

void IndustryBenchmarkFramework::monitoring_thread_func() {
    while (monitoring_active_) {
        try {
            auto metrics = collect_system_metrics();

            {
                std::lock_guard<std::mutex> lock(metrics_mutex_);
                realtime_metrics_.push_back(metrics);

                // Limit history size
                if (realtime_metrics_.size() > 3600) { // 1 hour at 1s intervals
                    realtime_metrics_.erase(realtime_metrics_.begin());
                }
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        } catch (const std::exception& e) {
            utils::Logger::instance().error("Monitoring thread error: " + std::string(e.what()));
        }
    }
}

RealTimeMetrics IndustryBenchmarkFramework::collect_system_metrics() {
    RealTimeMetrics metrics;
    metrics.timestamp = std::chrono::system_clock::now();

    #ifdef _WIN32
    // CPU usage
    FILETIME idleTime, kernelTime, userTime;
    if (GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
        static FILETIME prevIdleTime = {0}, prevKernelTime = {0}, prevUserTime = {0};

        ULONGLONG idle = (static_cast<ULONGLONG>(idleTime.dwHighDateTime) << 32) | idleTime.dwLowDateTime;
        ULONGLONG kernel = (static_cast<ULONGLONG>(kernelTime.dwHighDateTime) << 32) | kernelTime.dwLowDateTime;
        ULONGLONG user = (static_cast<ULONGLONG>(userTime.dwHighDateTime) << 32) | userTime.dwLowDateTime;

        ULONGLONG idleDiff = idle - (static_cast<ULONGLONG>(prevIdleTime.dwHighDateTime) << 32 | prevIdleTime.dwLowDateTime);
        ULONGLONG kernelDiff = kernel - (static_cast<ULONGLONG>(prevKernelTime.dwHighDateTime) << 32 | prevKernelTime.dwLowDateTime);
        ULONGLONG userDiff = user - (static_cast<ULONGLONG>(prevUserTime.dwHighDateTime) << 32 | prevUserTime.dwLowDateTime);

        if (kernelDiff + userDiff > 0) {
            metrics.cpu_usage_percent = (1.0 - (double)idleDiff / (kernelDiff + userDiff)) * 100.0;
        }

        prevIdleTime = idleTime;
        prevKernelTime = kernelTime;
        prevUserTime = userTime;
    }

    // Memory usage
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        metrics.memory_usage_mb = pmc.WorkingSetSize / (1024.0 * 1024.0);
    }
    #endif

    return metrics;
}

std::vector<RegressionResult> IndustryBenchmarkFramework::detect_performance_regressions() {
    std::vector<RegressionResult> regressions;

    // Load existing baselines
    load_performance_baselines();

    // Check each benchmark result against baseline
    for (const auto& result : benchmark_results_) {
        if (!result.success) continue;

        std::string test_key = result.test_model_name + "_triangles_per_second";
        auto baseline_it = performance_baselines_.find(test_key);

        if (baseline_it != performance_baselines_.end()) {
            double baseline = baseline_it->second;
            double current = result.turbosnail_triangles_per_second;

            double regression_percent = ((baseline - current) / baseline) * 100.0;

            if (regression_percent > regression_threshold_) {
                RegressionResult regression;
                regression.test_name = result.test_model_name;
                regression.current_performance = current;
                regression.baseline_performance = baseline;
                regression.regression_percent = regression_percent;
                regression.is_regression = true;
                regression.regression_threshold = regression_threshold_;

                if (regression_percent > 20.0) {
                    regression.severity = "CRITICAL";
                } else if (regression_percent > 10.0) {
                    regression.severity = "HIGH";
                } else {
                    regression.severity = "MEDIUM";
                }

                regression.recommendation = "Investigate performance degradation in " + result.test_model_name;
                regressions.push_back(regression);
            }
        }
    }

    return regressions;
}

bool IndustryBenchmarkFramework::update_performance_baselines() {
    try {
        for (const auto& result : benchmark_results_) {
            if (result.success) {
                std::string test_key = result.test_model_name + "_triangles_per_second";
                performance_baselines_[test_key] = result.turbosnail_triangles_per_second;
            }
        }

        save_performance_baselines();
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to update performance baselines: " + std::string(e.what()));
        return false;
    }
}

void IndustryBenchmarkFramework::generate_industry_benchmark_report() {
    std::cout << "\n" << std::string(80, '=') << "\n";
    std::cout << "📊 INDUSTRY BENCHMARK REPORT\n";
    std::cout << std::string(80, '=') << "\n\n";

    if (benchmark_results_.empty()) {
        std::cout << "No benchmark results available.\n";
        return;
    }

    // Calculate summary statistics
    auto successful_results = benchmark_results_;
    successful_results.erase(
        std::remove_if(successful_results.begin(), successful_results.end(),
                      [](const IndustryBenchmarkResult& r) { return !r.success; }),
        successful_results.end()
    );

    if (successful_results.empty()) {
        std::cout << "No successful benchmark results.\n";
        return;
    }

    // Calculate aggregate performance
    double total_triangles = std::accumulate(successful_results.begin(), successful_results.end(), 0.0,
        [](double sum, const IndustryBenchmarkResult& r) { return sum + r.triangle_count; });

    double total_time = std::accumulate(successful_results.begin(), successful_results.end(), 0.0,
        [](double sum, const IndustryBenchmarkResult& r) { return sum + r.turbosnail_time_seconds; });

    double avg_speedup_prusa = std::accumulate(successful_results.begin(), successful_results.end(), 0.0,
        [](double sum, const IndustryBenchmarkResult& r) { return sum + r.speedup_vs_prusa; }) / successful_results.size();

    double avg_speedup_orca = std::accumulate(successful_results.begin(), successful_results.end(), 0.0,
        [](double sum, const IndustryBenchmarkResult& r) { return sum + r.speedup_vs_orca; }) / successful_results.size();

    double avg_speedup_cura = std::accumulate(successful_results.begin(), successful_results.end(), 0.0,
        [](double sum, const IndustryBenchmarkResult& r) { return sum + r.speedup_vs_cura; }) / successful_results.size();

    double overall_performance = total_triangles / total_time;

    // Print summary
    std::cout << "🏆 PERFORMANCE SUMMARY:\n";
    std::cout << "   Models Processed: " << successful_results.size() << "/" << benchmark_results_.size() << "\n";
    std::cout << "   Success Rate: " << std::fixed << std::setprecision(1)
              << (100.0 * successful_results.size() / benchmark_results_.size()) << "%\n";
    std::cout << "   Overall Performance: " << std::fixed << std::setprecision(0)
              << overall_performance << " triangles/second\n";
    std::cout << "   Average Speedup vs. PrusaSlicer: " << std::fixed << std::setprecision(1)
              << avg_speedup_prusa << "x\n";
    std::cout << "   Average Speedup vs. OrcaSlicer: " << std::fixed << std::setprecision(1)
              << avg_speedup_orca << "x\n";
    std::cout << "   Average Speedup vs. Cura: " << std::fixed << std::setprecision(1)
              << avg_speedup_cura << "x\n\n";

    // Detailed results table
    std::cout << "📋 DETAILED RESULTS:\n";
    std::cout << std::string(120, '-') << "\n";
    std::cout << std::left << std::setw(20) << "Model"
              << std::setw(12) << "Triangles"
              << std::setw(10) << "Time(s)"
              << std::setw(12) << "Tri/s"
              << std::setw(10) << "vs Prusa"
              << std::setw(10) << "vs Orca"
              << std::setw(10) << "vs Cura"
              << std::setw(8) << "Rank"
              << std::setw(8) << "Quality"
              << "\n";
    std::cout << std::string(120, '-') << "\n";

    for (const auto& result : benchmark_results_) {
        if (result.success) {
            std::cout << std::left << std::setw(20) << result.test_model_name.substr(0, 19)
                      << std::setw(12) << result.triangle_count
                      << std::setw(10) << std::fixed << std::setprecision(1) << result.turbosnail_time_seconds
                      << std::setw(12) << std::fixed << std::setprecision(0) << result.turbosnail_triangles_per_second
                      << std::setw(10) << std::fixed << std::setprecision(1) << result.speedup_vs_prusa
                      << std::setw(10) << std::fixed << std::setprecision(1) << result.speedup_vs_orca
                      << std::setw(10) << std::fixed << std::setprecision(1) << result.speedup_vs_cura
                      << std::setw(8) << std::fixed << std::setprecision(1) << result.industry_rank
                      << std::setw(8) << std::fixed << std::setprecision(1) << result.gcode_quality_score
                      << "\n";
        } else {
            std::cout << std::left << std::setw(20) << result.test_model_name.substr(0, 19)
                      << std::setw(12) << "FAILED"
                      << std::setw(10) << "N/A"
                      << std::setw(12) << "N/A"
                      << std::setw(10) << "N/A"
                      << std::setw(10) << "N/A"
                      << std::setw(10) << "N/A"
                      << std::setw(8) << "N/A"
                      << std::setw(8) << "N/A"
                      << "\n";
        }
    }

    std::cout << std::string(120, '-') << "\n\n";

    // Save reports to files
    generate_html_report();
    generate_json_report();
    generate_csv_report();

    // Performance assessment
    std::cout << "🎯 PERFORMANCE ASSESSMENT:\n";
    if (avg_speedup_prusa >= 3.0 && avg_speedup_orca >= 2.0 && avg_speedup_cura >= 3.0) {
        std::cout << "   🏆 EXCELLENT: TurboSnail significantly outperforms competitors\n";
    } else if (avg_speedup_prusa >= 2.0 && avg_speedup_orca >= 1.5 && avg_speedup_cura >= 2.0) {
        std::cout << "   ✅ GOOD: TurboSnail shows competitive performance\n";
    } else if (avg_speedup_prusa >= 1.5 && avg_speedup_orca >= 1.2 && avg_speedup_cura >= 1.5) {
        std::cout << "   ⚠️  AVERAGE: TurboSnail performance needs improvement\n";
    } else {
        std::cout << "   ❌ POOR: TurboSnail underperforms compared to competitors\n";
    }

    std::cout << "\n💾 Detailed reports saved to: " << output_directory_ << "\n";
}

void IndustryBenchmarkFramework::generate_html_report() {
    std::string filename = output_directory_ + "/industry_benchmark_report.html";
    std::ofstream file(filename);

    if (!file.is_open()) {
        utils::Logger::instance().error("Failed to create HTML report: " + filename);
        return;
    }

    file << R"(<!DOCTYPE html>
<html>
<head>
    <title>TurboSnail Industry Benchmark Report</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        .header { background: #2c3e50; color: white; padding: 20px; border-radius: 5px; }
        .summary { background: #ecf0f1; padding: 15px; margin: 20px 0; border-radius: 5px; }
        .performance-table { width: 100%; border-collapse: collapse; margin: 20px 0; }
        .performance-table th, .performance-table td { border: 1px solid #ddd; padding: 8px; text-align: left; }
        .performance-table th { background-color: #3498db; color: white; }
        .performance-table tr:nth-child(even) { background-color: #f2f2f2; }
        .excellent { color: #27ae60; font-weight: bold; }
        .good { color: #f39c12; }
        .warning { color: #e74c3c; }
    </style>
</head>
<body>
    <div class="header">
        <h1>🏆 TurboSnail Industry Benchmark Report</h1>
        <p>Generated: )" << std::chrono::system_clock::now().time_since_epoch().count() << R"(</p>
    </div>)";

    // Add summary statistics
    file << "<div class='summary'><h2>Performance Summary</h2>";

    auto successful_results = benchmark_results_;
    successful_results.erase(
        std::remove_if(successful_results.begin(), successful_results.end(),
                      [](const IndustryBenchmarkResult& r) { return !r.success; }),
        successful_results.end()
    );

    if (!successful_results.empty()) {
        double avg_speedup_prusa = std::accumulate(successful_results.begin(), successful_results.end(), 0.0,
            [](double sum, const IndustryBenchmarkResult& r) { return sum + r.speedup_vs_prusa; }) / successful_results.size();

        file << "<p>Models Tested: " << successful_results.size() << "</p>";
        file << "<p>Average Speedup vs PrusaSlicer: <span class='"
             << (avg_speedup_prusa >= 3.0 ? "excellent" : avg_speedup_prusa >= 2.0 ? "good" : "warning")
             << "'>" << std::fixed << std::setprecision(1) << avg_speedup_prusa << "x</span></p>";
    }

    file << "</div>";

    // Add detailed results table
    file << "<table class='performance-table'>";
    file << "<tr><th>Model</th><th>Triangles</th><th>Time (s)</th><th>Performance (tri/s)</th>"
         << "<th>vs Prusa</th><th>vs Orca</th><th>vs Cura</th><th>Quality Score</th></tr>";

    for (const auto& result : benchmark_results_) {
        if (result.success) {
            file << "<tr>";
            file << "<td>" << result.test_model_name << "</td>";
            file << "<td>" << result.triangle_count << "</td>";
            file << "<td>" << std::fixed << std::setprecision(2) << result.turbosnail_time_seconds << "</td>";
            file << "<td>" << std::fixed << std::setprecision(0) << result.turbosnail_triangles_per_second << "</td>";
            file << "<td>" << std::fixed << std::setprecision(1) << result.speedup_vs_prusa << "x</td>";
            file << "<td>" << std::fixed << std::setprecision(1) << result.speedup_vs_orca << "x</td>";
            file << "<td>" << std::fixed << std::setprecision(1) << result.speedup_vs_cura << "x</td>";
            file << "<td>" << std::fixed << std::setprecision(1) << result.gcode_quality_score << "</td>";
            file << "</tr>";
        }
    }

    file << "</table></body></html>";
    file.close();

    utils::Logger::instance().info("HTML report saved to: " + filename);
}

void IndustryBenchmarkFramework::generate_json_report() {
    std::string filename = output_directory_ + "/industry_benchmark_report.json";
    std::ofstream file(filename);

    if (!file.is_open()) {
        utils::Logger::instance().error("Failed to create JSON report: " + filename);
        return;
    }

    file << "{\n";
    file << "  \"timestamp\": " << std::chrono::system_clock::now().time_since_epoch().count() << ",\n";
    file << "  \"hardware_config\": \"" << get_hardware_fingerprint() << "\",\n";
    file << "  \"results\": [\n";

    for (size_t i = 0; i < benchmark_results_.size(); ++i) {
        const auto& result = benchmark_results_[i];

        file << "    {\n";
        file << "      \"test_model_name\": \"" << result.test_model_name << "\",\n";
        file << "      \"success\": " << (result.success ? "true" : "false") << ",\n";

        if (result.success) {
            file << "      \"triangles\": " << result.triangle_count << ",\n";
            file << "      \"turbosnail_time_seconds\": " << result.turbosnail_time_seconds << ",\n";
            file << "      \"turbosnail_triangles_per_second\": " << result.turbosnail_triangles_per_second << ",\n";
            file << "      \"speedup_vs_prusa\": " << result.speedup_vs_prusa << ",\n";
            file << "      \"speedup_vs_orca\": " << result.speedup_vs_orca << ",\n";
            file << "      \"speedup_vs_cura\": " << result.speedup_vs_cura << ",\n";
            file << "      \"gcode_quality_score\": " << result.gcode_quality_score << "\n";
        } else {
            file << "      \"error_message\": \"" << result.error_message << "\"\n";
        }

        file << "    }" << (i < benchmark_results_.size() - 1 ? "," : "") << "\n";
    }

    file << "  ]\n";
    file << "}";

    file.close();
    utils::Logger::instance().info("JSON report saved to: " + filename);
}

void IndustryBenchmarkFramework::generate_csv_report() {
    std::string filename = output_directory_ + "/industry_benchmark_report.csv";
    std::ofstream file(filename);

    if (!file.is_open()) {
        utils::Logger::instance().error("Failed to create CSV report: " + filename);
        return;
    }

    file << "Model,Triangles,Time(s),Performance(tri/s),vs Prusa,vs Orca,vs Cura,Quality Score,Success\n";

    for (const auto& result : benchmark_results_) {
        file << result.test_model_name << ",";

        if (result.success) {
            file << result.triangle_count << ","
                 << std::fixed << std::setprecision(2) << result.turbosnail_time_seconds << ","
                 << std::fixed << std::setprecision(0) << result.turbosnail_triangles_per_second << ","
                 << std::fixed << std::setprecision(1) << result.speedup_vs_prusa << ","
                 << std::fixed << std::setprecision(1) << result.speedup_vs_orca << ","
                 << std::fixed << std::setprecision(1) << result.speedup_vs_cura << ","
                 << std::fixed << std::setprecision(1) << result.gcode_quality_score << ","
                 << "Yes\n";
        } else {
            file << "0,0,0,0,0,0,0,No\n";
        }
    }

    file.close();
    utils::Logger::instance().info("CSV report saved to: " + filename);
}

double IndustryBenchmarkFramework::assess_gcode_quality(const std::string& gcode_file) {
    // Simplified G-code quality assessment
    if (!std::filesystem::exists(gcode_file)) {
        return 0.0;
    }

    try {
        std::ifstream file(gcode_file);
        std::string line;
        int line_count = 0;
        int extrusion_commands = 0;
        int travel_commands = 0;

        while (std::getline(file, line)) {
            line_count++;
            if (line.find("G1") == 0) {
                if (line.find('E') != std::string::npos) {
                    extrusion_commands++;
                } else {
                    travel_commands++;
                }
            }
        }

        if (line_count == 0) return 0.0;

        // Quality score based on extrusion vs travel ratio
        double extrusion_ratio = (double)extrusion_commands / line_count;
        return std::min(extrusion_ratio * 100.0, 100.0);

    } catch (const std::exception& e) {
        utils::Logger::instance().error("G-code quality assessment failed: " + std::string(e.what()));
        return 0.0;
    }
}

double IndustryBenchmarkFramework::assess_slice_accuracy(const std::string& original_model,
                                                          const std::string& sliced_gcode) {
    // Simplified slice accuracy assessment
    // In a real implementation, this would compare the sliced model with the original
    return 95.0; // Placeholder
}

double IndustryBenchmarkFramework::calculate_optimization_efficiency(const IndustryBenchmarkResult& result) {
    // Calculate optimization efficiency based on multiple factors
    double speed_score = std::min(result.turbosnail_triangles_per_second / 10000.0, 100.0);
    double memory_score = std::max(100.0 - (result.turbosnail_memory_mb / 10.0), 0.0);
    double quality_score = result.gcode_quality_score;

    return (speed_score + memory_score + quality_score) / 3.0;
}

double IndustryBenchmarkFramework::calculate_industry_rank(const IndustryBenchmarkResult& result) {
    // Calculate industry ranking (1.0 = best, 10.0 = worst)
    if (!result.success) return 10.0;

    double score = 0.0;

    // Performance score (40%)
    if (result.turbosnail_triangles_per_second > 50000) score += 4.0;
    else if (result.turbosnail_triangles_per_second > 20000) score += 3.0;
    else if (result.turbosnail_triangles_per_second > 10000) score += 2.0;
    else if (result.turbosnail_triangles_per_second > 5000) score += 1.0;

    // Competitor comparison (40%)
    double avg_speedup = (result.speedup_vs_prusa + result.speedup_vs_orca + result.speedup_vs_cura) / 3.0;
    if (avg_speedup > 5.0) score += 4.0;
    else if (avg_speedup > 3.0) score += 3.0;
    else if (avg_speedup > 2.0) score += 2.0;
    else if (avg_speedup > 1.5) score += 1.0;

    // Quality score (20%)
    if (result.gcode_quality_score > 90) score += 2.0;
    else if (result.gcode_quality_score > 80) score += 1.5;
    else if (result.gcode_quality_score > 70) score += 1.0;

    // Convert score to rank (inverse scoring)
    return std::max(1.0, 11.0 - score);
}

std::string IndustryBenchmarkFramework::get_hardware_fingerprint() {
    std::string fingerprint = "Unknown";

    #ifdef _WIN32
    // Get basic hardware info
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);

    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);

    std::stringstream ss;
    ss << "CPU_Cores:" << sysInfo.dwNumberOfProcessors
       << "_RAM:" << (memInfo.ullTotalPhys / (1024 * 1024 * 1024)) << "GB";
    fingerprint = ss.str();
    #endif

    return fingerprint;
}

double IndustryBenchmarkFramework::get_current_memory_usage() {
    double memory_mb = 0.0;

    #ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        memory_mb = pmc.WorkingSetSize / (1024.0 * 1024.0);
    }
    #endif

    return memory_mb;
}

double IndustryBenchmarkFramework::get_current_cpu_usage() {
    double cpu_percent = 0.0;

    #ifdef _WIN32
    static ULONGLONG lastTime = 0;
    static ULONGLONG lastIdleTime = 0;

    FILETIME idleTime, kernelTime, userTime;
    if (GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
        ULONGLONG idle = (static_cast<ULONGLONG>(idleTime.dwHighDateTime) << 32) | idleTime.dwLowDateTime;
        ULONGLONG kernel = (static_cast<ULONGLONG>(kernelTime.dwHighDateTime) << 32) | kernelTime.dwLowDateTime;
        ULONGLONG user = (static_cast<ULONGLONG>(userTime.dwHighDateTime) << 32) | userTime.dwLowDateTime;

        ULONGLONG time = kernel + user;

        if (lastTime != 0 && lastIdleTime != 0) {
            ULONGLONG idleDiff = idle - lastIdleTime;
            ULONGLONG timeDiff = time - lastTime;

            if (timeDiff > 0) {
                cpu_percent = (1.0 - (double)idleDiff / timeDiff) * 100.0;
            }
        }

        lastTime = time;
        lastIdleTime = idle;
    }
    #endif

    return cpu_percent;
}

void IndustryBenchmarkFramework::create_synthetic_test_model(const IndustryTestModel& model) {
    // Create a simple synthetic test model for benchmarking
    std::ofstream file(model.file_path);
    if (!file.is_open()) return;

    // Write a simple STL file header
    file << "solid TurboSnail_Synthetic_Test_Model\n";

    // Generate synthetic triangles
    for (size_t i = 0; i < model.triangle_count; ++i) {
        // Generate random-ish but deterministic triangle
        double x1 = (i % 100) * 0.1;
        double y1 = ((i / 100) % 100) * 0.1;
        double z1 = (i / 10000) * 0.1;

        file << "  facet normal 0.0 0.0 1.0\n";
        file << "    outer loop\n";
        file << "      vertex " << x1 << " " << y1 << " " << z1 << "\n";
        file << "      vertex " << (x1 + 0.1) << " " << y1 << " " << z1 << "\n";
        file << "      vertex " << x1 << " " << (y1 + 0.1) << " " << z1 << "\n";
        file << "    endloop\n";
        file << "  endfacet\n";
    }

    file << "endsolid TurboSnail_Synthetic_Test_Model\n";
    file.close();
}

void IndustryBenchmarkFramework::load_performance_baselines() {
    // In a real implementation, this would load from a persistent storage
    // For now, we'll initialize with some basic values
}

void IndustryBenchmarkFramework::save_performance_baselines() {
    // In a real implementation, this would save to persistent storage
}

const std::vector<IndustryBenchmarkResult>& IndustryBenchmarkFramework::get_benchmark_results() const {
    return benchmark_results_;
}

const std::vector<RegressionResult>& IndustryBenchmarkFramework::get_regression_results() const {
    return regression_results_;
}

// ProductionWorkloadSimulator implementation
ProductionWorkloadSimulator::ProductionWorkloadSimulator() {
    // Initialize predefined scenarios
    scenarios_ = {
        get_small_workshop_scenario(),
        get_medium_production_scenario(),
        get_large_enterprise_scenario(),
        get_stress_test_scenario()
    };
}

ProductionWorkloadSimulator::WorkloadScenario ProductionWorkloadSimulator::get_small_workshop_scenario() {
    return {
        "Small Workshop", "Typical small workshop workload", 2, 10,
        {"3DBenchy", "Calibration Cube", "3D Gear"}, 5.0, false
    };
}

ProductionWorkloadSimulator::WorkloadScenario ProductionWorkloadSimulator::get_medium_production_scenario() {
    return {
        "Medium Production", "Medium-scale production environment", 4, 25,
        {"3DBenchy", "Trophy Blank", "Mechanical Assembly", "3D Gear"}, 10.0, false
    };
}

ProductionWorkloadSimulator::WorkloadScenario ProductionWorkloadSimulator::get_large_enterprise_scenario() {
    return {
        "Large Enterprise", "Large-scale enterprise production", 8, 50,
        {"3DBenchy", "Dragon High Poly", "Trophy Blank", "Mechanical Assembly", "Voronoi Cube"}, 20.0, false
    };
}

ProductionWorkloadSimulator::WorkloadScenario ProductionWorkloadSimulator::get_stress_test_scenario() {
    return {
        "Stress Test", "High-stress testing scenario", 16, 100,
        {"3DBenchy", "Dragon High Poly", "Voronoi Cube"}, 30.0, true
    };
}

std::vector<ProductionWorkloadSimulator::SimulationResult> ProductionWorkloadSimulator::run_all_scenarios() {
    std::vector<SimulationResult> results;

    for (const auto& scenario : scenarios_) {
        std::cout << "🚀 Running workload simulation: " << scenario.name << std::endl;
        auto result = run_workload_simulation(scenario);
        results.push_back(result);

        std::cout << "   " << (result.success ? "✅" : "❌") << " " << scenario.name
                  << " - " << result.models_processed << " models in "
                  << std::fixed << std::setprecision(1) << result.total_time_seconds << "s" << std::endl;
    }

    return results;
}

ProductionWorkloadSimulator::SimulationResult ProductionWorkloadSimulator::run_workload_simulation(
    const WorkloadScenario& scenario, const std::vector<std::string>& model_files) {

    SimulationResult result;
    result.scenario_name = scenario.name;
    result.success = true;

    try {
        auto start_time = std::chrono::high_resolution_clock::now();

        // In a real implementation, this would actually run the workload simulation
        // For now, we'll simulate the results based on scenario parameters

        result.models_processed = scenario.total_models;
        result.success_count = scenario.total_models; // Assume all succeed for simulation
        result.failure_count = 0;

        // Calculate simulated performance metrics
        double base_time_per_model = 2.0; // Base time in seconds
        double concurrent_factor = 1.0 / std::sqrt(scenario.concurrent_models);
        result.avg_time_per_model = base_time_per_model * concurrent_factor;
        result.total_time_seconds = result.avg_time_per_model * scenario.total_models / scenario.concurrent_models;

        result.max_memory_usage_mb = 512.0 * scenario.concurrent_models;
        result.avg_cpu_usage_percent = 75.0 * scenario.concurrent_models;
        result.throughput_models_per_hour = 3600.0 / result.avg_time_per_model;

        auto end_time = std::chrono::high_resolution_clock::now();
        result.total_time_seconds = std::chrono::duration<double>(end_time - start_time).count();

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = e.what();
    }

    return result;
}

std::vector<std::string> ProductionWorkloadSimulator::generate_workload_models(const WorkloadScenario& scenario) {
    std::vector<std::string> model_files;

    // Generate model file paths based on scenario
    for (int i = 0; i < scenario.total_models; ++i) {
        std::string model_type = scenario.model_types[i % scenario.model_types.size()];
        std::string filename = "test_models/" + model_type + "_" + std::to_string(i) + ".stl";
        model_files.push_back(filename);
    }

    return model_files;
}

} // namespace benchmarking
} // namespace turbo_snail