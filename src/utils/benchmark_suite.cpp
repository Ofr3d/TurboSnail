#include "benchmark_suite.hpp"
#include "../core/mako_pipeline.hpp"
#include "math_utils.hpp"
#include <algorithm>
#include <numeric>
#include <fstream>
#include <sstream>
#include <chrono>
#include <thread>
#include <future>
#include <random>
#include <filesystem>
#include <cmath>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#include <sys/sysinfo.h>
#endif

namespace mako {
namespace utils {

// PIMPL implementation
class BenchmarkSuite::Impl {
public:
    SystemProfile cached_system_profile;
    bool system_profiled = false;
    std::chrono::steady_clock::time_point start_time;
    
    // Memory monitoring
    size_t peak_memory_usage = 0;
    std::vector<size_t> memory_samples;
    bool memory_monitoring_active = false;
    
    // Progress tracking
    int current_test = 0;
    int total_tests = 0;
    std::string current_test_name;
    
    void start_memory_monitoring() {
        memory_monitoring_active = true;
        peak_memory_usage = 0;
        memory_samples.clear();
        
        // Start background memory monitoring thread
        std::thread([this]() {
            while (memory_monitoring_active) {
                size_t current_memory = get_current_memory_usage();
                memory_samples.push_back(current_memory);
                peak_memory_usage = std::max(peak_memory_usage, current_memory);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }).detach();
    }
    
    void stop_memory_monitoring() {
        memory_monitoring_active = false;
        std::this_thread::sleep_for(std::chrono::milliseconds(150)); // Wait for thread to finish
    }
    
    size_t get_current_memory_usage() const {
#ifdef _WIN32
        PROCESS_MEMORY_COUNTERS_EX pmc;
        GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc));
        return pmc.WorkingSetSize / (1024 * 1024); // Convert to MB
#else
        struct rusage usage;
        getrusage(RUSAGE_SELF, &usage);
        return usage.ru_maxrss / 1024; // Convert to MB (Linux reports in KB)
#endif
    }
    
    double get_average_memory_usage() const {
        if (memory_samples.empty()) return 0.0;
        
        double sum = std::accumulate(memory_samples.begin(), memory_samples.end(), 0.0);
        return sum / memory_samples.size();
    }
};

BenchmarkSuite::BenchmarkSuite() 
    : pimpl_(std::make_unique<Impl>()),
      continuous_monitoring_enabled_(false),
      profiling_enabled_(false),
      memory_limit_mb_(4096), // 4GB default limit
      time_limit_seconds_(300.0) { // 5 minutes default limit
    
    Logger::info("Initializing MakoSlicer Benchmark Suite");
    
    // Register default configurations
    add_configuration("basic", benchmark_configs::create_balanced_config());
    add_configuration("speed", benchmark_configs::create_speed_config());
    add_configuration("quality", benchmark_configs::create_quality_config());
    add_configuration("ai_disabled", benchmark_configs::create_ai_disabled_config());
    add_configuration("ai_full", benchmark_configs::create_ai_full_config());
    
    // Profile system
    profile_system();
}

BenchmarkSuite::~BenchmarkSuite() {
    if (pimpl_->memory_monitoring_active) {
        pimpl_->stop_memory_monitoring();
    }
}

void BenchmarkSuite::register_standard_tests() {
    Logger::info("Registering standard benchmark tests");
    
    auto tests = benchmark_tests::create_standard_suite();
    for (const auto& test : tests) {
        register_test(test);
    }
}

void BenchmarkSuite::register_test(const BenchmarkTest& test) {
    registered_tests_[test.name] = test;
    Logger::info("Registered benchmark test: " + test.name);
}

BenchmarkResult BenchmarkSuite::run_single_test(const std::string& test_name) {
    if (registered_tests_.find(test_name) == registered_tests_.end()) {
        throw std::invalid_argument("Test not found: " + test_name);
    }
    
    const auto& test = registered_tests_[test_name];
    const auto& config = configurations_["basic"]; // Default config
    
    Logger::info("Running benchmark test: " + test_name);
    return execute_benchmark(test, config, "basic");
}

std::vector<BenchmarkResult> BenchmarkSuite::run_all_tests() {
    std::vector<BenchmarkResult> results;
    
    pimpl_->total_tests = registered_tests_.size();
    pimpl_->current_test = 0;
    
    Logger::info("Running all " + std::to_string(pimpl_->total_tests) + " benchmark tests");
    
    for (const auto& [test_name, test] : registered_tests_) {
        pimpl_->current_test++;
        pimpl_->current_test_name = test_name;
        
        Logger::info("Progress: " + std::to_string(pimpl_->current_test) + "/" + 
                     std::to_string(pimpl_->total_tests) + " - " + test_name);
        
        try {
            auto result = run_single_test(test_name);
            results.push_back(result);
        } catch (const std::exception& e) {
            Logger::error("Test failed: " + test_name + " - " + e.what());
            
            // Create failed result
            BenchmarkResult failed_result;
            failed_result.test_name = test_name;
            failed_result.success_rate = 0.0;
            failed_result.error_messages.push_back(e.what());
            results.push_back(failed_result);
        }
    }
    
    Logger::info("Completed all benchmark tests");
    return results;
}

std::vector<BenchmarkResult> BenchmarkSuite::compare_configurations(
    const std::vector<std::string>& config_names, const std::string& test_name) {
    
    if (registered_tests_.find(test_name) == registered_tests_.end()) {
        throw std::invalid_argument("Test not found: " + test_name);
    }
    
    const auto& test = registered_tests_[test_name];
    std::vector<BenchmarkResult> results;
    
    Logger::info("Comparing " + std::to_string(config_names.size()) + 
                 " configurations for test: " + test_name);
    
    for (const auto& config_name : config_names) {
        if (configurations_.find(config_name) == configurations_.end()) {
            Logger::warning("Configuration not found: " + config_name);
            continue;
        }
        
        const auto& config = configurations_[config_name];
        auto result = execute_benchmark(test, config, config_name);
        results.push_back(result);
        
        Logger::info("Completed configuration: " + config_name + 
                     " - Time: " + std::to_string(result.average_processing_time_ms) + "ms");
    }
    
    return results;
}

std::vector<BenchmarkResult> BenchmarkSuite::benchmark_ai_systems(
    const std::vector<std::string>& test_meshes) {
    
    std::vector<BenchmarkResult> results;
    
    // Test configurations with different AI systems enabled/disabled
    std::vector<std::pair<std::string, core::MakoSlicingConfig>> ai_configs = {
        {"no_ai", benchmark_configs::create_ai_disabled_config()},
        {"genetic_only", []() {
            auto config = benchmark_configs::create_ai_disabled_config();
            config.ai_preferences.enable_genetic_optimization = true;
            return config;
        }()},
        {"neural_only", []() {
            auto config = benchmark_configs::create_ai_disabled_config();
            config.ai_preferences.enable_neural_prediction = true;
            return config;
        }()},
        {"rl_only", []() {
            auto config = benchmark_configs::create_ai_disabled_config();
            config.ai_preferences.enable_rl_adaptation = true;
            return config;
        }()},
        {"all_ai", benchmark_configs::create_ai_full_config()}
    };
    
    for (const auto& [config_name, config] : ai_configs) {
        BenchmarkTest ai_test;
        ai_test.name = "ai_benchmark_" + config_name;
        ai_test.description = "AI system benchmark: " + config_name;
        ai_test.test_files = test_meshes;
        ai_test.config = config;
        ai_test.iterations = 3;
        
        auto result = execute_benchmark(ai_test, config, config_name);
        results.push_back(result);
        
        Logger::info("AI benchmark completed: " + config_name + 
                     " - Quality: " + std::to_string(result.average_surface_quality) +
                     " - Time: " + std::to_string(result.average_processing_time_ms) + "ms");
    }
    
    return results;
}

BenchmarkResult BenchmarkSuite::execute_benchmark(
    const BenchmarkTest& test,
    const core::MakoSlicingConfig& config,
    const std::string& config_name) {
    
    BenchmarkResult result;
    result.test_name = test.name;
    result.configuration_name = config_name;
    result.total_runs = test.iterations * test.test_files.size();
    result.successful_runs = 0;
    result.timestamp = get_system_timestamp();
    result.system_info = pimpl_->cached_system_profile.cpu_info;
    result.cpu_cores = pimpl_->cached_system_profile.available_cores;
    result.gpu_info = pimpl_->cached_system_profile.gpu_info;
    
    std::vector<core::SlicingResult> slicing_results;
    
    // Start memory monitoring if enabled
    if (test.measure_memory) {
        pimpl_->start_memory_monitoring();
    }
    
    PerformanceTimer total_timer;
    total_timer.start();
    
    // Run benchmark iterations
    for (int iteration = 0; iteration < test.iterations; iteration++) {
        for (const std::string& test_file : test.test_files) {
            PerformanceTimer iteration_timer;
            iteration_timer.start();
            
            try {
                // Create pipeline with test configuration
                core::MakoPipeline pipeline(config);
                
                // Process the test file
                auto slicing_result = pipeline.process_file(test_file, "", false);
                
                iteration_timer.stop();
                double iteration_time = iteration_timer.get_elapsed_milliseconds();
                
                // Record results
                result.individual_times_ms.push_back(iteration_time);
                slicing_results.push_back(slicing_result);
                result.successful_runs++;
                
                // Calculate quality score
                double quality_score = (slicing_result.predicted_surface_quality + 
                                       slicing_result.predicted_adhesion_quality + 
                                       slicing_result.predicted_dimensional_accuracy + 
                                       slicing_result.predicted_strength) / 4.0;
                result.individual_quality_scores.push_back(quality_score);
                
                if (test.measure_memory) {
                    result.individual_memory_usage_mb.push_back(pimpl_->get_current_memory_usage());
                }
                
            } catch (const std::exception& e) {
                iteration_timer.stop();
                result.error_messages.push_back("File: " + test_file + " - " + e.what());
                Logger::warning("Benchmark iteration failed: " + std::string(e.what()));
            }
        }
    }
    
    total_timer.stop();
    
    // Stop memory monitoring
    if (test.measure_memory) {
        pimpl_->stop_memory_monitoring();
    }
    
    // Calculate statistics
    if (!result.individual_times_ms.empty()) {
        auto time_stats = calculate_statistics(result.individual_times_ms);
        result.average_processing_time_ms = time_stats.mean;
        result.min_processing_time_ms = time_stats.min_value;
        result.max_processing_time_ms = time_stats.max_value;
        result.std_dev_processing_time_ms = time_stats.std_deviation;
    }
    
    if (!result.individual_quality_scores.empty()) {
        auto quality_stats = calculate_statistics(result.individual_quality_scores);
        result.average_surface_quality = quality_stats.mean;
    }
    
    if (test.measure_memory) {
        result.peak_memory_usage_mb = static_cast<double>(pimpl_->peak_memory_usage);
        result.average_memory_usage_mb = pimpl_->get_average_memory_usage();
    }
    
    // Calculate aggregate metrics from slicing results
    if (!slicing_results.empty()) {
        double total_print_time = 0.0;
        double total_material = 0.0;
        double total_energy = 0.0;
        double total_surface_quality = 0.0;
        double total_adhesion_quality = 0.0;
        double total_dimensional_accuracy = 0.0;
        double total_strength = 0.0;
        
        double total_speed_improvement = 0.0;
        double total_quality_improvement = 0.0;
        double total_strength_improvement = 0.0;
        double total_material_savings = 0.0;
        
        int ai_genetic_count = 0;
        int ai_neural_count = 0;
        int ai_rl_count = 0;
        double total_ai_time = 0.0;
        
        for (const auto& sr : slicing_results) {
            total_print_time += sr.estimated_print_time;
            total_material += sr.estimated_material_usage;
            total_energy += sr.estimated_energy_usage;
            total_surface_quality += sr.predicted_surface_quality;
            total_adhesion_quality += sr.predicted_adhesion_quality;
            total_dimensional_accuracy += sr.predicted_dimensional_accuracy;
            total_strength += sr.predicted_strength;
            
            total_speed_improvement += sr.speed_improvement;
            total_quality_improvement += sr.quality_improvement;
            total_strength_improvement += sr.strength_improvement;
            total_material_savings += sr.material_savings;
            
            if (sr.ai_optimizations.genetic_optimization_applied) ai_genetic_count++;
            if (sr.ai_optimizations.neural_prediction_used) ai_neural_count++;
            if (sr.ai_optimizations.rl_adaptation_enabled) ai_rl_count++;
            
            total_ai_time += sr.processing_times.ai_optimization_ms;
        }
        
        int num_results = static_cast<int>(slicing_results.size());
        result.average_print_time_min = total_print_time / num_results;
        result.average_material_usage_g = total_material / num_results;
        result.average_energy_usage_kwh = total_energy / num_results;
        result.average_surface_quality = total_surface_quality / num_results;
        result.average_adhesion_quality = total_adhesion_quality / num_results;
        result.average_dimensional_accuracy = total_dimensional_accuracy / num_results;
        result.average_strength_prediction = total_strength / num_results;
        
        result.speed_improvement_percent = total_speed_improvement / num_results;
        result.quality_improvement_percent = total_quality_improvement / num_results;
        result.strength_improvement_percent = total_strength_improvement / num_results;
        result.material_savings_percent = total_material_savings / num_results;
        
        result.genetic_algorithm_usage_percent = (static_cast<double>(ai_genetic_count) / num_results) * 100.0;
        result.neural_network_usage_percent = (static_cast<double>(ai_neural_count) / num_results) * 100.0;
        result.rl_adaptation_usage_percent = (static_cast<double>(ai_rl_count) / num_results) * 100.0;
        result.ai_optimization_time_ms = total_ai_time / num_results;
    }
    
    // Calculate success rate
    result.success_rate = static_cast<double>(result.successful_runs) / result.total_runs;
    
    // Compare to baseline if requested
    if (test.compare_to_baseline && performance_baselines_.find(test.name) != performance_baselines_.end()) {
        const auto& baseline = performance_baselines_[test.name];
        result.baseline_time_ms = baseline.average_processing_time_ms;
        result.baseline_quality = baseline.average_surface_quality;
        
        if (baseline.average_processing_time_ms > 0.0) {
            result.performance_ratio = result.average_processing_time_ms / baseline.average_processing_time_ms;
        }
    }
    
    return result;
}

BenchmarkSuite::SystemProfile BenchmarkSuite::profile_system() {
    if (pimpl_->system_profiled) {
        return pimpl_->cached_system_profile;
    }
    
    SystemProfile profile;
    
    // CPU information
    profile.available_cores = static_cast<int>(std::thread::hardware_concurrency());
    profile.cpu_info = "CPU cores: " + std::to_string(profile.available_cores);
    
    // Memory information
#ifdef _WIN32
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);
    profile.total_memory_gb = static_cast<double>(memInfo.ullTotalPhys) / (1024.0 * 1024.0 * 1024.0);
#else
    struct sysinfo memInfo;
    sysinfo(&memInfo);
    profile.total_memory_gb = static_cast<double>(memInfo.totalram * memInfo.mem_unit) / (1024.0 * 1024.0 * 1024.0);
#endif
    
    // GPU information (simplified)
    profile.gpu_acceleration_available = false; // Would detect CUDA/OpenCL
    profile.gpu_info = "No GPU acceleration detected";
    
    // OS information
#ifdef _WIN32
    profile.os_info = "Windows";
#else
    profile.os_info = "Linux/Unix";
#endif
    
    // Available optimizations
    profile.available_optimizations = {"Multi-threading", "Memory pooling", "SIMD instructions"};
    
    pimpl_->cached_system_profile = profile;
    pimpl_->system_profiled = true;
    
    return profile;
}

void BenchmarkSuite::log_system_info() {
    auto profile = profile_system();
    
    Logger::info("=== System Profile ===");
    Logger::info("CPU: " + profile.cpu_info);
    Logger::info("Memory: " + std::to_string(profile.total_memory_gb) + " GB");
    Logger::info("GPU: " + profile.gpu_info);
    Logger::info("OS: " + profile.os_info);
    Logger::info("Available cores: " + std::to_string(profile.available_cores));
    Logger::info("GPU acceleration: " + (profile.gpu_acceleration_available ? "Yes" : "No"));
    Logger::info("======================");
}

BenchmarkSuite::StatisticalSummary BenchmarkSuite::calculate_statistics(const std::vector<double>& values) {
    if (values.empty()) {
        return StatisticalSummary{};
    }
    
    StatisticalSummary stats;
    stats.sample_count = static_cast<int>(values.size());
    
    // Sort values for percentile calculations
    std::vector<double> sorted_values = values;
    std::sort(sorted_values.begin(), sorted_values.end());
    
    // Basic statistics
    stats.min_value = sorted_values.front();
    stats.max_value = sorted_values.back();
    stats.median = sorted_values[sorted_values.size() / 2];
    
    // Mean
    stats.mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    
    // Standard deviation
    double variance = 0.0;
    for (double value : values) {
        variance += (value - stats.mean) * (value - stats.mean);
    }
    variance /= values.size();
    stats.std_deviation = std::sqrt(variance);
    
    // Percentiles
    auto percentile_index = [&](double p) {
        return static_cast<size_t>((p / 100.0) * (sorted_values.size() - 1));
    };
    
    stats.percentile_95 = sorted_values[percentile_index(95)];
    stats.percentile_99 = sorted_values[percentile_index(99)];
    
    return stats;
}

BenchmarkSuite::PerformanceAnalysis BenchmarkSuite::analyze_results(const std::vector<BenchmarkResult>& results) {
    PerformanceAnalysis analysis;
    
    if (results.empty()) {
        analysis.analysis_summary = "No results to analyze";
        analysis.performance_grade = "N/A";
        return analysis;
    }
    
    // Calculate overall metrics
    double avg_processing_time = 0.0;
    double avg_quality = 0.0;
    double avg_success_rate = 0.0;
    double total_ai_usage = 0.0;
    
    for (const auto& result : results) {
        avg_processing_time += result.average_processing_time_ms;
        avg_quality += (result.average_surface_quality + result.average_adhesion_quality) / 2.0;
        avg_success_rate += result.success_rate;
        total_ai_usage += (result.genetic_algorithm_usage_percent + 
                          result.neural_network_usage_percent + 
                          result.rl_adaptation_usage_percent) / 3.0;
    }
    
    avg_processing_time /= results.size();
    avg_quality /= results.size();
    avg_success_rate /= results.size();
    total_ai_usage /= results.size();
    
    // Performance scoring (0-100)
    double speed_score = std::max(0.0, 100.0 - (avg_processing_time / 1000.0) * 10.0); // Penalty for slow processing
    double quality_score = avg_quality * 100.0;
    double reliability_score = avg_success_rate * 100.0;
    double ai_utilization_score = total_ai_usage;
    
    analysis.overall_score = (speed_score + quality_score + reliability_score + ai_utilization_score) / 4.0;
    analysis.overall_score = std::max(0.0, std::min(100.0, analysis.overall_score));
    
    // Generate grade
    analysis.performance_grade = grade_performance(analysis.overall_score);
    
    // Key metrics
    analysis.key_metrics["average_processing_time_ms"] = avg_processing_time;
    analysis.key_metrics["average_quality"] = avg_quality;
    analysis.key_metrics["success_rate"] = avg_success_rate;
    analysis.key_metrics["ai_utilization"] = total_ai_usage;
    analysis.key_metrics["overall_score"] = analysis.overall_score;
    
    // Generate insights
    if (avg_processing_time > 5000.0) {
        analysis.performance_insights.push_back("Processing time is high - consider optimization");
    }
    if (avg_quality > 0.8) {
        analysis.performance_insights.push_back("Excellent quality predictions achieved");
    }
    if (avg_success_rate < 0.9) {
        analysis.performance_insights.push_back("Success rate below 90% - investigate failures");
    }
    if (total_ai_usage > 50.0) {
        analysis.performance_insights.push_back("Good AI system utilization");
    }
    
    // Generate recommendations
    analysis.optimization_recommendations = generate_recommendations(results[0]); // Use first result as representative
    
    // Summary
    std::ostringstream summary;
    summary << "Performance Analysis Summary:\n";
    summary << "- Overall Score: " << std::fixed << std::setprecision(1) << analysis.overall_score << "/100 (" << analysis.performance_grade << ")\n";
    summary << "- Average Processing Time: " << format_duration(avg_processing_time) << "\n";
    summary << "- Average Quality Score: " << std::fixed << std::setprecision(2) << avg_quality << "/1.0\n";
    summary << "- Success Rate: " << std::fixed << std::setprecision(1) << avg_success_rate * 100.0 << "%\n";
    summary << "- AI Utilization: " << std::fixed << std::setprecision(1) << total_ai_usage << "%";
    
    analysis.analysis_summary = summary.str();
    
    return analysis;
}

std::string BenchmarkSuite::generate_summary_report(const std::vector<BenchmarkResult>& results) {
    if (results.empty()) {
        return "No benchmark results to report.";
    }
    
    std::ostringstream report;
    
    report << "# MakoSlicer Benchmark Report\n\n";
    report << "Generated: " << get_system_timestamp() << "\n";
    report << "System: " << pimpl_->cached_system_profile.cpu_info << "\n";
    report << "Total Tests: " << results.size() << "\n\n";
    
    // Performance analysis
    auto analysis = analyze_results(results);
    report << "## Performance Analysis\n\n";
    report << analysis.analysis_summary << "\n\n";
    
    // Individual test results
    report << "## Individual Test Results\n\n";
    for (const auto& result : results) {
        report << "### " << result.test_name << " (" << result.configuration_name << ")\n";
        report << "- Processing Time: " << format_duration(result.average_processing_time_ms) << "\n";
        report << "- Quality Score: " << std::fixed << std::setprecision(2) << result.average_surface_quality << "\n";
        report << "- Success Rate: " << std::fixed << std::setprecision(1) << result.success_rate * 100.0 << "%\n";
        report << "- Memory Usage: " << format_memory(result.peak_memory_usage_mb) << "\n";
        
        if (result.ai_optimization_time_ms > 0.0) {
            report << "- AI Optimization Time: " << format_duration(result.ai_optimization_time_ms) << "\n";
        }
        
        if (!result.error_messages.empty()) {
            report << "- Errors: " << result.error_messages.size() << "\n";
        }
        
        report << "\n";
    }
    
    // Performance insights
    if (!analysis.performance_insights.empty()) {
        report << "## Performance Insights\n\n";
        for (const auto& insight : analysis.performance_insights) {
            report << "- " << insight << "\n";
        }
        report << "\n";
    }
    
    // Optimization recommendations
    if (!analysis.optimization_recommendations.empty()) {
        report << "## Optimization Recommendations\n\n";
        for (const auto& recommendation : analysis.optimization_recommendations) {
            report << "- " << recommendation << "\n";
        }
        report << "\n";
    }
    
    return report.str();
}

std::string BenchmarkSuite::grade_performance(double score) {
    if (score >= 90.0) return "A";
    if (score >= 80.0) return "B";
    if (score >= 70.0) return "C";
    if (score >= 60.0) return "D";
    return "F";
}

std::vector<std::string> BenchmarkSuite::generate_recommendations(const BenchmarkResult& result) {
    std::vector<std::string> recommendations;
    
    if (result.average_processing_time_ms > 3000.0) {
        recommendations.push_back("Consider enabling more AI optimizations to improve processing speed");
    }
    
    if (result.average_surface_quality < 0.7) {
        recommendations.push_back("Enable neural network predictions to improve quality estimates");
    }
    
    if (result.peak_memory_usage_mb > 2000.0) {
        recommendations.push_back("Memory usage is high - consider reducing batch sizes");
    }
    
    if (result.success_rate < 0.9) {
        recommendations.push_back("Investigate and fix causes of processing failures");
    }
    
    if (result.ai_optimization_time_ms < 100.0 && result.average_processing_time_ms > 1000.0) {
        recommendations.push_back("AI optimization time is low - consider enabling more AI systems");
    }
    
    if (result.genetic_algorithm_usage_percent < 50.0) {
        recommendations.push_back("Consider enabling genetic algorithm optimization");
    }
    
    return recommendations;
}

std::string BenchmarkSuite::format_duration(double milliseconds) const {
    if (milliseconds < 1000.0) {
        return std::to_string(static_cast<int>(milliseconds)) + "ms";
    } else if (milliseconds < 60000.0) {
        return std::to_string(milliseconds / 1000.0) + "s";
    } else {
        return std::to_string(milliseconds / 60000.0) + "min";
    }
}

std::string BenchmarkSuite::format_memory(double megabytes) const {
    if (megabytes < 1024.0) {
        return std::to_string(static_cast<int>(megabytes)) + "MB";
    } else {
        return std::to_string(megabytes / 1024.0) + "GB";
    }
}

std::string BenchmarkSuite::get_system_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    
    std::ostringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

void BenchmarkSuite::add_configuration(const std::string& name, const core::MakoSlicingConfig& config) {
    configurations_[name] = config;
    Logger::info("Added benchmark configuration: " + name);
}

// Predefined benchmark configurations
namespace benchmark_configs {
    
core::MakoSlicingConfig create_speed_config() {
    core::MakoSlicingConfig config;
    config.ai_preferences.speed_priority = 0.7;
    config.ai_preferences.quality_priority = 0.2;
    config.ai_preferences.strength_priority = 0.05;
    config.ai_preferences.material_priority = 0.05;
    config.ai_preferences.performance_vs_quality_balance = 0.8;
    return config;
}

core::MakoSlicingConfig create_quality_config() {
    core::MakoSlicingConfig config;
    config.ai_preferences.quality_priority = 0.6;
    config.ai_preferences.strength_priority = 0.2;
    config.ai_preferences.speed_priority = 0.15;
    config.ai_preferences.material_priority = 0.05;
    config.ai_preferences.performance_vs_quality_balance = 0.3;
    return config;
}

core::MakoSlicingConfig create_balanced_config() {
    core::MakoSlicingConfig config;
    config.ai_preferences.speed_priority = 0.3;
    config.ai_preferences.quality_priority = 0.4;
    config.ai_preferences.strength_priority = 0.2;
    config.ai_preferences.material_priority = 0.1;
    config.ai_preferences.performance_vs_quality_balance = 0.5;
    return config;
}

core::MakoSlicingConfig create_ai_disabled_config() {
    core::MakoSlicingConfig config;
    config.ai_preferences.enable_genetic_optimization = false;
    config.ai_preferences.enable_neural_prediction = false;
    config.ai_preferences.enable_rl_adaptation = false;
    return config;
}

core::MakoSlicingConfig create_ai_full_config() {
    core::MakoSlicingConfig config;
    config.ai_preferences.enable_genetic_optimization = true;
    config.ai_preferences.enable_neural_prediction = true;
    config.ai_preferences.enable_rl_adaptation = true;
    config.ai_preferences.speed_priority = 0.25;
    config.ai_preferences.quality_priority = 0.35;
    config.ai_preferences.strength_priority = 0.25;
    config.ai_preferences.material_priority = 0.15;
    return config;
}

} // namespace benchmark_configs

// Standard benchmark test generators
namespace benchmark_tests {
    
std::vector<BenchmarkTest> create_standard_suite() {
    std::vector<BenchmarkTest> tests;
    
    // Basic functionality test
    BenchmarkTest basic_test;
    basic_test.name = "basic_functionality";
    basic_test.description = "Basic slicing functionality test";
    basic_test.test_files = {"test_cube_20mm.stl"};
    basic_test.iterations = 3;
    basic_test.config = benchmark_configs::create_balanced_config();
    tests.push_back(basic_test);
    
    // Speed optimization test
    BenchmarkTest speed_test;
    speed_test.name = "speed_optimization";
    speed_test.description = "Speed-focused optimization test";
    speed_test.test_files = {"test_cube_20mm.stl", "test_pyramid_15mm.stl"};
    speed_test.iterations = 5;
    speed_test.config = benchmark_configs::create_speed_config();
    tests.push_back(speed_test);
    
    // Quality optimization test
    BenchmarkTest quality_test;
    quality_test.name = "quality_optimization";
    quality_test.description = "Quality-focused optimization test";
    quality_test.test_files = {"test_detailed_model.stl"};
    quality_test.iterations = 3;
    quality_test.config = benchmark_configs::create_quality_config();
    tests.push_back(quality_test);
    
    return tests;
}

} // namespace benchmark_tests

} // namespace utils
} // namespace mako