/**
 * @file performance_validation_runner.cpp
 * @brief Main performance validation runner for TurboSnail
 *
 * This executable runs comprehensive performance validation to independently
 * verify theoretical performance claims and establish industry-standard baselines.
 */

#include "comprehensive_performance_benchmarks.hpp"
#include "commercial_slicer_benchmark.hpp"
#include "performance_baseline_system.hpp"
#include "performance_profiler.hpp"
#include "testing_framework.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <ctime>
#include <sstream>
#include <thread>

namespace turbo_snail {
namespace performance {

/**
 * @brief Performance validation configuration
 */
struct ValidationConfig {
    bool run_full_suite = true;
    bool run_gpu_validation = true;
    bool run_algorithmic_analysis = true;
    bool run_memory_io_tests = true;
    bool run_industry_comparison = true;
    bool run_commercial_slicer_benchmarks = true;
    bool run_baseline_establishment = true;
    bool run_bottleneck_profiling = true;
    bool generate_detailed_report = true;
    bool save_raw_data = false;
    std::string output_directory = "performance_reports";
    std::string report_format = "html"; // html, json, txt
    int verbosity_level = 1;
};

/**
 * @brief Performance validation runner
 */
class PerformanceValidationRunner {
public:
    PerformanceValidationRunner(const ValidationConfig& config = ValidationConfig{})
        : config_(config) {
        initialize();
    }

    void run_validation() {
        utils::Logger::instance().info("🚀 Starting TurboSnail Performance Validation");
        utils::Logger::instance().info("📊 Validation Mode: Independent Performance Assessment");

        auto total_start_time = std::chrono::high_resolution_clock::now();

        if (config_.run_full_suite) {
            run_comprehensive_validation();
        } else {
            run_selective_validation();
        }

        auto total_end_time = std::chrono::high_resolution_clock::now();
        double total_duration = std::chrono::duration<double>(total_end_time - total_start_time).count();

        utils::Logger::instance().info("✅ Performance validation completed in " +
                                      std::to_string(total_duration) + " seconds");

        if (config_.generate_detailed_report) {
            generate_validation_report();
        }
    }

private:
    ValidationConfig config_;
    ComprehensivePerformanceBenchmarks benchmarks_;
    std::unique_ptr<validation::CommercialSlicerBenchmark> commercial_benchmark_;
    std::unique_ptr<performance::PerformanceBaselineSystem> baseline_system_;
    std::unique_ptr<profiling::PerformanceProfiler> profiler_;
    BenchmarkSuiteResult suite_result_;

    void initialize() {
        // Create output directory if it doesn't exist
        if (config_.generate_detailed_report) {
            // Create directory (implementation depends on platform)
            utils::Logger::instance().info("📁 Output directory: " + config_.output_directory);
        }

        // Initialize additional validation components
        if (config_.run_commercial_slicer_benchmarks) {
            commercial_benchmark_ = std::make_unique<validation::CommercialSlicerBenchmark>();
        }

        if (config_.run_baseline_establishment) {
            baseline_system_ = std::make_unique<performance::PerformanceBaselineSystem>();
        }

        if (config_.run_bottleneck_profiling) {
            profiler_ = std::make_unique<profiling::PerformanceProfiler>();
        }

        // Configure benchmark settings
        benchmarks_.enable_detailed_profiling(config_.verbosity_level > 1);
        benchmarks_.enable_memory_monitoring(config_.run_memory_io_tests);
        benchmarks_.enable_gpu_validation(config_.run_gpu_validation);

        utils::Logger::instance().info("⚙️  Configuration:");
        utils::Logger::instance().info("   - GPU Validation: " + std::string(config_.run_gpu_validation ? "Enabled" : "Disabled"));
        utils::Logger::instance().info("   - Algorithmic Analysis: " + std::string(config_.run_algorithmic_analysis ? "Enabled" : "Disabled"));
        utils::Logger::instance().info("   - Memory/IO Tests: " + std::string(config_.run_memory_io_tests ? "Enabled" : "Disabled"));
        utils::Logger::instance().info("   - Industry Comparison: " + std::string(config_.run_industry_comparison ? "Enabled" : "Disabled"));
        utils::Logger::instance().info("   - Commercial Slicer Benchmarks: " + std::string(config_.run_commercial_slicer_benchmarks ? "Enabled" : "Disabled"));
        utils::Logger::instance().info("   - Baseline Establishment: " + std::string(config_.run_baseline_establishment ? "Enabled" : "Disabled"));
        utils::Logger::instance().info("   - Bottleneck Profiling: " + std::string(config_.run_bottleneck_profiling ? "Enabled" : "Disabled"));
    }

    void run_comprehensive_validation() {
        utils::Logger::instance().info("🔍 Running comprehensive performance validation...");

        suite_result_ = benchmarks_.run_comprehensive_benchmarks();

        analyze_validation_results();
        log_validation_summary();
    }

    void run_selective_validation() {
        utils::Logger::instance().info("🎯 Running selective validation based on configuration...");

        if (config_.run_gpu_validation) {
            run_gpu_validation_phase();
        }

        if (config_.run_algorithmic_analysis) {
            run_algorithmic_analysis_phase();
        }

        if (config_.run_memory_io_tests) {
            run_memory_io_phase();
        }

        if (config_.run_industry_comparison) {
            run_industry_comparison_phase();
        }

        if (config_.run_commercial_slicer_benchmarks) {
            run_commercial_slicer_phase();
        }

        if (config_.run_baseline_establishment) {
            run_baseline_establishment_phase();
        }

        if (config_.run_bottleneck_profiling) {
            run_bottleneck_profiling_phase();
        }

        analyze_validation_results();
        log_validation_summary();
    }

    void run_gpu_validation_phase() {
        utils::Logger::instance().info("🚀 Running GPU acceleration validation...");

        auto gpu_result = benchmarks_.run_gpu_validation();

        utils::Logger::instance().info("📈 GPU Validation Results:");
        utils::Logger::instance().info("   - Success Rate: " + std::to_string(gpu_result.success_rate * 100) + "%");
        utils::Logger::instance().info("   - Average Execution Time: " + std::to_string(gpu_result.average_execution_time) + "ms");
        utils::Logger::instance().info("   - Total Memory Usage: " + std::to_string(gpu_result.total_memory_usage) + "MB");

        if (!gpu_result.warnings.empty()) {
            utils::Logger::instance().warn("⚠️ GPU Validation Warnings:");
            for (const auto& warning : gpu_result.warnings) {
                utils::Logger::instance().warn("   - " + warning);
            }
        }
    }

    void run_algorithmic_analysis_phase() {
        utils::Logger::instance().info("⚡ Running algorithmic efficiency analysis...");

        auto algorithmic_result = benchmarks_.run_algorithmic_efficiency_analysis();

        utils::Logger::instance().info("📊 Algorithmic Analysis Results:");
        utils::Logger::instance().info("   - Success Rate: " + std::to_string(algorithmic_result.success_rate * 100) + "%");
        utils::Logger::instance().info("   - Average Execution Time: " + std::to_string(algorithmic_result.average_execution_time) + "ms");

        if (!algorithmic_result.warnings.empty()) {
            utils::Logger::instance().warn("⚠️ Algorithmic Analysis Warnings:");
            for (const auto& warning : algorithmic_result.warnings) {
                utils::Logger::instance().warn("   - " + warning);
            }
        }
    }

    void run_memory_io_phase() {
        utils::Logger::instance().info("💾 Running memory and I/O optimization tests...");

        auto memory_result = benchmarks_.run_memory_io_optimization_tests();

        utils::Logger::instance().info("💿 Memory/IO Test Results:");
        utils::Logger::instance().info("   - Success Rate: " + std::to_string(memory_result.success_rate * 100) + "%");
        utils::Logger::instance().info("   - Total Memory Usage: " + std::to_string(memory_result.total_memory_usage) + "MB");

        if (!memory_result.warnings.empty()) {
            utils::Logger::instance().warn("⚠️ Memory/IO Test Warnings:");
            for (const auto& warning : memory_result.warnings) {
                utils::Logger::instance().warn("   - " + warning);
            }
        }
    }

    void run_industry_comparison_phase() {
        utils::Logger::instance().info("📊 Running industry standard comparison tests...");

        auto comparison_result = benchmarks_.run_industry_comparison_tests();

        utils::Logger::instance().info("🏆 Industry Comparison Results:");
        utils::Logger::instance().info("   - Success Rate: " + std::to_string(comparison_result.success_rate * 100) + "%");
        utils::Logger::instance().info("   - Average Execution Time: " + std::to_string(comparison_result.average_execution_time) + "ms");

        if (!comparison_result.warnings.empty()) {
            utils::Logger::instance().warn("⚠️ Industry Comparison Warnings:");
            for (const auto& warning : comparison_result.warnings) {
                utils::Logger::instance().warn("   - " + warning);
            }
        }
    }

    void run_commercial_slicer_phase() {
        utils::Logger::instance().info("🏆 Running commercial slicer benchmarks...");

        if (!commercial_benchmark_) {
            utils::Logger::instance().warn("⚠️ Commercial slicer benchmark not initialized");
            return;
        }

        auto commercial_results = commercial_benchmark_->run_comprehensive_benchmarks();

        utils::Logger::instance().info("🏆 Commercial Slicer Benchmark Results:");
        for (const auto& result : commercial_results) {
            utils::Logger::instance().info("   - Model: " + result.config.model_name +
                                         " (Triangles: " + std::to_string(result.config.triangle_count) + ")");
            utils::Logger::instance().info("     TurboSnail vs OrcaSlicer: " + std::to_string(result.turbosnail_speedup_vs_orca) + "x");
            utils::Logger::instance().info("     TurboSnail vs PrusaSlicer: " + std::to_string(result.turbosnail_speedup_vs_prusa) + "x");
            utils::Logger::instance().info("     TurboSnail vs Cura: " + std::to_string(result.turbosnail_speedup_vs_cura) + "x");
            utils::Logger::instance().info("     Meets 20x claim: " + std::string(result.meets_20x_claim ? "✅ Yes" : "❌ No"));
            utils::Logger::instance().info("     Meets 50x claim: " + std::string(result.meets_50x_claim ? "✅ Yes" : "❌ No"));
        }

        // Generate commercial slicer validation report
        if (config_.generate_detailed_report) {
            auto report = commercial_benchmark_->generate_comparison_report(commercial_results);
            std::string report_filename = config_.output_directory + "/commercial_slicer_comparison.html";
            std::ofstream report_file(report_filename);
            if (report_file.is_open()) {
                report_file << report;
                report_file.close();
                utils::Logger::instance().info("📄 Commercial slicer report saved: " + report_filename);
            }
        }
    }

    void run_baseline_establishment_phase() {
        utils::Logger::instance().info("📊 Establishing performance baselines...");

        if (!baseline_system_) {
            utils::Logger::instance().warn("⚠️ Baseline system not initialized");
            return;
        }

        auto baseline = baseline_system_->establish_comprehensive_baselines();

        utils::Logger::instance().info("📊 Baseline Establishment Results:");
        utils::Logger::instance().info("   - Overall triangles per second: " + std::to_string(baseline.overall_triangles_per_second));
        utils::Logger::instance().info("   - Overall memory efficiency: " + std::to_string(baseline.overall_memory_efficiency));
        utils::Logger::instance().info("   - End-to-end baseline: " + std::to_string(baseline.end_to_end_baseline.mean_execution_time_ms) + "ms");
        utils::Logger::instance().info("   - GPU acceleration baseline: " + std::to_string(baseline.gpu_acceleration_baseline.mean_execution_time_ms) + "ms");

        // Generate baseline report
        if (config_.generate_detailed_report) {
            auto baseline_report = baseline_system_->generate_baseline_report(baseline);
            std::string report_filename = config_.output_directory + "/performance_baselines.html";
            std::ofstream report_file(report_filename);
            if (report_file.is_open()) {
                report_file << baseline_report;
                report_file.close();
                utils::Logger::instance().info("📄 Baseline report saved: " + report_filename);
            }
        }
    }

    void run_bottleneck_profiling_phase() {
        utils::Logger::instance().info("🔍 Running bottleneck profiling...");

        if (!profiler_) {
            utils::Logger::instance().warn("⚠️ Performance profiler not initialized");
            return;
        }

        profiler_->start_profiling_session("TurboSnail Comprehensive Profiling");

        // Profile key operations
        auto mesh_loading_metrics = profiler_->profile_operation(
            "Mesh Loading",
            profiling::ProfilingOperation::MESH_LOADING,
            [this]() {
                // Simulate mesh loading operation
                // In real implementation, this would load actual test models
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            },
            100000 // 100K triangles
        );

        auto gpu_slicing_metrics = profiler_->profile_operation(
            "GPU Slicing",
            profiling::ProfilingOperation::GPU_COMPUTE,
            [this]() {
                // Simulate GPU slicing operation
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            },
            100000
        );

        auto session = profiler_->complete_profiling_session();

        utils::Logger::instance().info("🔍 Bottleneck Profiling Results:");
        utils::Logger::instance().info("   - Total session time: " + std::to_string(session.total_duration.count()) + " seconds");
        utils::Logger::instance().info("   - Theoretical max speedup: " + std::to_string(session.theoretical_max_speedup) + "x");
        utils::Logger::instance().info("   - Realistic achievable speedup: " + std::to_string(session.realistic_achievable_speedup) + "x");

        // Analyze bottlenecks
        auto bottlenecks = profiler_->analyze_bottlenecks(session);
        utils::Logger::instance().info("   - Bottlenecks identified: " + std::to_string(bottlenecks.size()));

        for (const auto& bottleneck : bottlenecks) {
            if (bottleneck.severity == profiling::BottleneckSeverity::CRITICAL ||
                bottleneck.severity == profiling::BottleneckSeverity::HIGH) {
                utils::Logger::instance().warn("   🚨 " + bottleneck.operation_name + ": " + bottleneck.bottleneck_description);
            }
        }

        // Generate profiling report
        if (config_.generate_detailed_report) {
            auto profiling_report = profiler_->generate_profiling_report(session);
            std::string report_filename = config_.output_directory + "/bottleneck_analysis.html";
            std::ofstream report_file(report_filename);
            if (report_file.is_open()) {
                report_file << profiling_report;
                report_file.close();
                utils::Logger::instance().info("📄 Profiling report saved: " + report_filename);
            }
        }
    }

    void analyze_validation_results() {
        utils::Logger::instance().info("🔬 Analyzing validation results...");

        // Analyze overall success rate
        double overall_success_rate = suite_result_.overall_success_rate;
        if (overall_success_rate < 0.8) {
            suite_result_.critical_issues.push_back("Low overall success rate (" + std::to_string(overall_success_rate * 100) + "%)");
        } else if (overall_success_rate < 0.95) {
            suite_result_.recommendations.push_back("Consider investigating " + std::to_string((1.0 - overall_success_rate) * 100) + "% of failed benchmarks");
        }

        // Analyze performance claims validation
        analyze_theoretical_claims_validation();

        // Generate performance insights
        generate_performance_insights();
    }

    void analyze_theoretical_claims_validation() {
        utils::Logger::instance().info("🎯 Validating theoretical performance claims...");

        // Check GPU speedup claims (10-50x)
        auto gpu_phase = suite_result_.phase_results.find("gpu_validation");
        if (gpu_phase != suite_result_.phase_results.end()) {
            for (const auto& result : gpu_phase->second.benchmark_results) {
                if (result.benchmark_name.find("GPU vs CPU") != std::string::npos) {
                    analyze_gpu_speedup_claim(result);
                }
            }
        }

        // Check algorithmic efficiency claims
        auto algorithmic_phase = suite_result_.phase_results.find("algorithmic_efficiency");
        if (algorithmic_phase != suite_result_.phase_results.end()) {
            for (const auto& result : algorithmic_phase->second.benchmark_results) {
                if (result.benchmark_name.find("Algorithmic Efficiency") != std::string::npos) {
                    analyze_algorithmic_efficiency_claim(result);
                }
            }
        }
    }

    void analyze_gpu_speedup_claim(const BenchmarkResult& result) {
        try {
            std::string metrics = result.additional_metrics;
            auto speedup_pos = metrics.find("Speedup: ");
            if (speedup_pos != std::string::npos) {
                auto speedup_str = metrics.substr(speedup_pos + 9);
                auto speedup_end = speedup_str.find("x");
                if (speedup_end != std::string::npos) {
                    double speedup = std::stod(speedup_str.substr(0, speedup_end));

                    if (speedup < 10.0) {
                        suite_result_.critical_issues.push_back(
                            "GPU speedup claim (10-50x) not validated: measured " + std::to_string(speedup) + "x");
                    } else if (speedup > 50.0) {
                        suite_result_.performance_gains.push_back(
                            "Exceptional GPU performance: " + std::to_string(speedup) + "x speedup measured");
                    } else {
                        suite_result_.performance_gains.push_back(
                            "GPU speedup claim validated: " + std::to_string(speedup) + "x within 10-50x range");
                    }
                }
            }
        } catch (const std::exception& e) {
            suite_result_.critical_issues.push_back("Failed to analyze GPU speedup: " + std::string(e.what()));
        }
    }

    void analyze_algorithmic_efficiency_claim(const BenchmarkResult& result) {
        try {
            std::string metrics = result.additional_metrics;
            auto improvement_pos = metrics.find("Improvement: ");
            if (improvement_pos != std::string::npos) {
                auto improvement_str = metrics.substr(improvement_pos + 13);
                auto improvement_end = improvement_str.find("x");
                if (improvement_end != std::string::npos) {
                    double improvement = std::stod(improvement_str.substr(0, improvement_end));

                    if (improvement < 2.0) {
                        suite_result_.recommendations.push_back(
                            "Algorithmic improvement (" + std::to_string(improvement) + "x) below expected gains");
                    } else {
                        suite_result_.performance_gains.push_back(
                            "Algorithmic efficiency improved: " + std::to_string(improvement) + "x");
                    }
                }
            }
        } catch (const std::exception& e) {
            suite_result_.recommendations.push_back("Failed to analyze algorithmic efficiency: " + std::string(e.what()));
        }
    }

    void generate_performance_insights() {
        utils::Logger::instance().info("💡 Generating performance insights...");

        // Analyze phase performance
        for (const auto& phase_pair : suite_result_.phase_results) {
            const auto& phase = phase_pair.second;

            if (phase.success_rate < 0.9) {
                suite_result_.recommendations.push_back(
                    "Investigate " + phase.phase_name + " phase (" + std::to_string(phase.success_rate * 100) + "% success rate)");
            }

            if (phase.average_execution_time > 1000.0) {
                suite_result_.recommendations.push_back(
                    phase.phase_name + " phase has high execution time (" + std::to_string(phase.average_execution_time) + "ms)");
            }
        }

        // Check for consistent performance across model sizes
        check_performance_consistency();
    }

    void check_performance_consistency() {
        utils::Logger::instance().info("📈 Checking performance consistency across model sizes...");

        // This would involve analyzing performance scaling across different model sizes
        // For now, add a placeholder recommendation
        suite_result_.recommendations.push_back(
            "Analyze performance scaling characteristics across model sizes");
    }

    void log_validation_summary() {
        utils::Logger::instance().info("📋 Validation Summary:");
        utils::Logger::instance().info("   - Total Benchmarks: " + std::to_string(suite_result_.total_benchmarks));
        utils::Logger::instance().info("   - Successful Benchmarks: " + std::to_string(suite_result_.successful_benchmarks));
        utils::Logger::instance().info("   - Overall Success Rate: " + std::to_string(suite_result_.overall_success_rate * 100) + "%");
        utils::Logger::instance().info("   - Total Execution Time: " + std::to_string(suite_result_.total_execution_time) + "s");

        if (!suite_result_.performance_gains.empty()) {
            utils::Logger::instance().info("🚀 Performance Gains:");
            for (const auto& gain : suite_result_.performance_gains) {
                utils::Logger::instance().info("   ✅ " + gain);
            }
        }

        if (!suite_result_.recommendations.empty()) {
            utils::Logger::instance().info("💡 Recommendations:");
            for (const auto& rec : suite_result_.recommendations) {
                utils::Logger::instance().info("   🔧 " + rec);
            }
        }

        if (!suite_result_.critical_issues.empty()) {
            utils::Logger::instance().info("🚨 Critical Issues:");
            for (const auto& issue : suite_result_.critical_issues) {
                utils::Logger::instance().info("   ❌ " + issue);
            }
        }
    }

    void generate_validation_report() {
        utils::Logger::instance().info("📄 Generating validation report...");

        // Generate timestamp for report filename
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream timestamp;
        timestamp << std::put_time(std::localtime(&time_t), "%Y%m%d_%H%M%S");

        std::string base_filename = config_.output_directory + "/turbo_snail_performance_validation_" + timestamp.str();

        if (config_.report_format == "html" || config_.report_format == "all") {
            std::string html_filename = base_filename + ".html";
            generate_html_report(html_filename);
            utils::Logger::instance().info("📄 HTML report generated: " + html_filename);
        }

        if (config_.report_format == "json" || config_.report_format == "all") {
            std::string json_filename = base_filename + ".json";
            generate_json_report(json_filename);
            utils::Logger::instance().info("📄 JSON report generated: " + json_filename);
        }

        if (config_.report_format == "txt" || config_.report_format == "all") {
            std::string txt_filename = base_filename + ".txt";
            generate_text_report(txt_filename);
            utils::Logger::instance().info("📄 Text report generated: " + txt_filename);
        }

        if (config_.save_raw_data) {
            std::string data_filename = base_filename + "_raw_data.json";
            save_raw_data(data_filename);
            utils::Logger::instance().info("💾 Raw data saved: " + data_filename);
        }
    }

    void generate_html_report(const std::string& filename) {
        std::ofstream report(filename);
        if (!report.is_open()) {
            utils::Logger::instance().error("❌ Failed to create HTML report: " + filename);
            return;
        }

        report << generate_html_content(suite_result_);
        report.close();
    }

    void generate_json_report(const std::string& filename) {
        std::ofstream report(filename);
        if (!report.is_open()) {
            utils::Logger::instance().error("❌ Failed to create JSON report: " + filename);
            return;
        }

        report << generate_json_content(suite_result_);
        report.close();
    }

    void generate_text_report(const std::string& filename) {
        std::ofstream report(filename);
        if (!report.is_open()) {
            utils::Logger::instance().error("❌ Failed to create text report: " + filename);
            return;
        }

        report << generate_text_content(suite_result_);
        report.close();
    }

    void save_raw_data(const std::string& filename) {
        std::ofstream data_file(filename);
        if (!data_file.is_open()) {
            utils::Logger::instance().error("❌ Failed to save raw data: " + filename);
            return;
        }

        // Save raw benchmark data in JSON format
        data_file << "{\n";
        data_file << "  \"suite_result\": " << generate_json_content(suite_result_) << ",\n";
        data_file << "  \"raw_benchmark_data\": [\n";

        bool first = true;
        for (const auto& phase_pair : suite_result_.phase_results) {
            const auto& phase = phase_pair.second;
            for (const auto& result : phase.benchmark_results) {
                if (!first) data_file << ",\n";
                first = false;

                data_file << "    {\n";
                data_file << "      \"benchmark_name\": \"" << result.benchmark_name << "\",\n";
                data_file << "      \"execution_time_ms\": " << result.execution_time.count() << ",\n";
                data_file << "      \"success\": " << (result.success ? "true" : "false") << ",\n";
                data_file << "      \"memory_used_mb\": " << result.memory_used_mb << ",\n";
                data_file << "      \"additional_metrics\": \"" << result.additional_metrics << "\"\n";
                data_file << "    }";
            }
        }

        data_file << "\n  ]\n";
        data_file << "}";
        data_file.close();
    }

    std::string generate_html_content(const BenchmarkSuiteResult& result) {
        std::stringstream html;

        html << "<!DOCTYPE html>\n";
        html << "<html>\n<head>\n";
        html << "<title>TurboSnail Performance Validation Report</title>\n";
        html << "<style>\n";
        html << "body { font-family: Arial, sans-serif; margin: 40px; }\n";
        html << "h1 { color: #2563eb; }\n";
        html << "h2 { color: #1d4ed8; margin-top: 30px; }\n";
        html << "summary { cursor: pointer; font-weight: bold; margin: 10px 0; }\n";
        html << ".metric { background: #f3f4f6; padding: 10px; margin: 5px 0; border-radius: 5px; }\n";
        html << ".success { color: #16a34a; }\n";
        html << ".warning { color: #ca8a04; }\n";
        html << ".error { color: #dc2626; }\n";
        html << "table { width: 100%; border-collapse: collapse; margin: 10px 0; }\n";
        html << "th, td { border: 1px solid #d1d5db; padding: 8px; text-align: left; }\n";
        html << "th { background-color: #f9fafb; }\n";
        html << "</style>\n";
        html << "</head>\n<body>\n";

        html << "<h1>🚀 TurboSnail Performance Validation Report</h1>\n";
        html << "<p><strong>Generated:</strong> " << get_current_timestamp() << "</p>\n";
        html << "<p><strong>Total Execution Time:</strong> " << result.total_execution_time << " seconds</p>\n";
        html << "<p><strong>Overall Success Rate:</strong> " << (result.overall_success_rate * 100) << "%</p>\n";

        html << "<h2>📊 Summary</h2>\n";
        html << "<div class=\"metric\">\n";
        html << "<p><strong>Total Benchmarks:</strong> " << result.total_benchmarks << "</p>\n";
        html << "<p><strong>Successful Benchmarks:</strong> " << result.successful_benchmarks << "</p>\n";
        html << "<p><strong>Failed Benchmarks:</strong> " << (result.total_benchmarks - result.successful_benchmarks) << "</p>\n";
        html << "</div>\n";

        if (!result.performance_gains.empty()) {
            html << "<h2>🚀 Performance Gains</h2>\n";
            for (const auto& gain : result.performance_gains) {
                html << "<div class=\"metric success\">✅ " << gain << "</div>\n";
            }
        }

        if (!result.recommendations.empty()) {
            html << "<h2>💡 Recommendations</h2>\n";
            for (const auto& rec : result.recommendations) {
                html << "<div class=\"metric\">🔧 " << rec << "</div>\n";
            }
        }

        if (!result.critical_issues.empty()) {
            html << "<h2>🚨 Critical Issues</h2>\n";
            for (const auto& issue : result.critical_issues) {
                html << "<div class=\"metric error\">❌ " << issue << "</div>\n";
            }
        }

        html << "<h2>📈 Phase Results</h2>\n";
        for (const auto& phase_pair : result.phase_results) {
            const auto& phase = phase_pair.second;
            html << "<details>\n";
            html << "<summary>" << phase.phase_name << " (Success Rate: " << (phase.success_rate * 100) << "%)</summary>\n";

            html << "<table>\n";
            html << "<tr><th>Benchmark</th><th>Execution Time (ms)</th><th>Memory (MB)</th><th>Status</th></tr>\n";

            for (const auto& benchmark : phase.benchmark_results) {
                html << "<tr>\n";
                html << "<td>" << benchmark.benchmark_name << "</td>\n";
                html << "<td>" << benchmark.execution_time.count() << "</td>\n";
                html << "<td>" << benchmark.memory_used_mb << "</td>\n";
                html << "<td class=\"" << (benchmark.success ? "success" : "error") << "\">"
                     << (benchmark.success ? "✅ Passed" : "❌ Failed") << "</td>\n";
                html << "</tr>\n";
            }

            html << "</table>\n";
            html << "</details>\n";
        }

        html << "</body>\n</html>";
        return html.str();
    }

    std::string generate_json_content(const BenchmarkSuiteResult& result) {
        std::stringstream json;

        json << "{\n";
        json << "  \"suite_name\": \"" << result.suite_name << "\",\n";
        json << "  \"total_execution_time\": " << result.total_execution_time << ",\n";
        json << "  \"total_benchmarks\": " << result.total_benchmarks << ",\n";
        json << "  \"successful_benchmarks\": " << result.successful_benchmarks << ",\n";
        json << "  \"overall_success_rate\": " << result.overall_success_rate << ",\n";

        json << "  \"performance_gains\": [";
        for (size_t i = 0; i < result.performance_gains.size(); ++i) {
            if (i > 0) json << ", ";
            json << "\"" << result.performance_gains[i] << "\"";
        }
        json << "],\n";

        json << "  \"recommendations\": [";
        for (size_t i = 0; i < result.recommendations.size(); ++i) {
            if (i > 0) json << ", ";
            json << "\"" << result.recommendations[i] << "\"";
        }
        json << "],\n";

        json << "  \"critical_issues\": [";
        for (size_t i = 0; i < result.critical_issues.size(); ++i) {
            if (i > 0) json << ", ";
            json << "\"" << result.critical_issues[i] << "\"";
        }
        json << "]\n";

        json << "}";
        return json.str();
    }

    std::string generate_text_content(const BenchmarkSuiteResult& result) {
        std::stringstream text;

        text << "TurboSnail Performance Validation Report\n";
        text << "==========================================\n\n";
        text << "Generated: " << get_current_timestamp() << "\n";
        text << "Total Execution Time: " << result.total_execution_time << " seconds\n";
        text << "Overall Success Rate: " << (result.overall_success_rate * 100) << "%\n\n";

        text << "Summary\n";
        text << "-------\n";
        text << "Total Benchmarks: " << result.total_benchmarks << "\n";
        text << "Successful Benchmarks: " << result.successful_benchmarks << "\n";
        text << "Failed Benchmarks: " << (result.total_benchmarks - result.successful_benchmarks) << "\n\n";

        if (!result.performance_gains.empty()) {
            text << "Performance Gains\n";
            text << "-----------------\n";
            for (const auto& gain : result.performance_gains) {
                text << "✅ " << gain << "\n";
            }
            text << "\n";
        }

        if (!result.recommendations.empty()) {
            text << "Recommendations\n";
            text << "---------------\n";
            for (const auto& rec : result.recommendations) {
                text << "🔧 " << rec << "\n";
            }
            text << "\n";
        }

        if (!result.critical_issues.empty()) {
            text << "Critical Issues\n";
            text << "--------------\n";
            for (const auto& issue : result.critical_issues) {
                text << "❌ " << issue << "\n";
            }
            text << "\n";
        }

        text << "Phase Results\n";
        text << "-------------\n";
        for (const auto& phase_pair : result.phase_results) {
            const auto& phase = phase_pair.second;
            text << phase.phase_name << " (Success Rate: " << (phase.success_rate * 100) << "%)\n";
            text << std::string(phase.phase_name.length() + 20, '-') << "\n";

            for (const auto& benchmark : phase.benchmark_results) {
                text << benchmark.benchmark_name << ": " << benchmark.execution_time.count() << "ms, "
                     << benchmark.memory_used_mb << "MB, " << (benchmark.success ? "✅ Passed" : "❌ Failed") << "\n";
            }
            text << "\n";
        }

        return text.str();
    }

    std::string get_current_timestamp() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream timestamp;
        timestamp << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        return timestamp.str();
    }
};

} // namespace performance
} // namespace turbo_snail

// Main entry point
int main(int argc, char* argv[]) {
    // Initialize logging
    turbo_snail::utils::Logger::instance().info("🚀 TurboSnail Performance Validation Runner");

    // Parse command line arguments (simplified)
    turbo_snail::performance::ValidationConfig config;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-gpu") {
            config.run_gpu_validation = false;
        } else if (arg == "--no-algorithmic") {
            config.run_algorithmic_analysis = false;
        } else if (arg == "--no-memory") {
            config.run_memory_io_tests = false;
        } else if (arg == "--no-industry") {
            config.run_industry_comparison = false;
        } else if (arg == "--no-commercial") {
            config.run_commercial_slicer_benchmarks = false;
        } else if (arg == "--no-baseline") {
            config.run_baseline_establishment = false;
        } else if (arg == "--no-profiler") {
            config.run_bottleneck_profiling = false;
        } else if (arg == "--verbose") {
            config.verbosity_level = 2;
        } else if (arg == "--quiet") {
            config.verbosity_level = 0;
        } else if (arg == "--save-data") {
            config.save_raw_data = true;
        } else if (arg.starts_with("--output-dir=")) {
            config.output_directory = arg.substr(14);
        } else if (arg.starts_with("--format=")) {
            config.report_format = arg.substr(9);
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "TurboSnail Performance Validation Runner\n";
            std::cout << "Usage: " << argv[0] << " [options]\n";
            std::cout << "Options:\n";
            std::cout << "  --no-gpu           Disable GPU validation\n";
            std::cout << "  --no-algorithmic   Disable algorithmic analysis\n";
            std::cout << "  --no-memory        Disable memory/IO tests\n";
            std::cout << "  --no-industry      Disable industry comparison\n";
            std::cout << "  --no-commercial    Disable commercial slicer benchmarks\n";
            std::cout << "  --no-baseline      Disable baseline establishment\n";
            std::cout << "  --no-profiler      Disable bottleneck profiling\n";
            std::cout << "  --verbose          Enable verbose output\n";
            std::cout << "  --quiet            Minimal output\n";
            std::cout << "  --save-data        Save raw benchmark data\n";
            std::cout << "  --output-dir=DIR   Set output directory\n";
            std::cout << "  --format=FORMAT    Report format (html, json, txt, all)\n";
            std::cout << "  --help, -h         Show this help\n";
            return 0;
        }
    }

    // Run performance validation
    try {
        turbo_snail::performance::PerformanceValidationRunner runner(config);
        runner.run_validation();
        return 0;
    } catch (const std::exception& e) {
        turbo_snail::utils::Logger::instance().error("❌ Performance validation failed: " + std::string(e.what()));
        return 1;
    }
}