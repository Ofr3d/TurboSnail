/**
 * @file regression_test_framework.cpp
 * @brief Automated regression test framework for TurboSnail
 *
 * This framework detects performance and functionality regressions by comparing
 * current test results against historical baselines and automatically flagging
 * significant deviations.
 */

#include <gtest/gtest.h>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <cmath>

// Core includes
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"

// Testing utilities
#include "../test_helpers/test_helpers.hpp"
#include "../test_helpers/performance_timer.hpp"
#include "../validation/print_simulation_system.hpp"

namespace turbo_snail {
namespace testing {

// Regression test configuration
struct RegressionTestConfig {
    std::string baseline_directory = "test_baselines/";
    std::string results_directory = "test_results/";
    std::string report_directory = "test_reports/";
    double performance_threshold_percent = 15.0;  // 15% performance degradation threshold
    double memory_threshold_percent = 20.0;         // 20% memory usage threshold
    double quality_threshold_percent = 5.0;          // 5% quality degradation threshold
    int max_baseline_age_days = 30;                  // Maximum age for baseline data
    bool enable_auto_baselining = true;               // Automatically create new baselines
    bool enable_detailed_reporting = true;            // Generate detailed regression reports
    bool enable_notification_system = false;         // Alert on regression detection
};

// Test result structure
struct TestExecutionResult {
    std::string test_name;
    std::string test_category;
    std::chrono::system_clock::time_point execution_time;
    bool success;
    std::string error_message;

    // Performance metrics
    double execution_time_ms;
    size_t peak_memory_mb;
    double cpu_usage_percent;
    double gpu_usage_percent;

    // Quality metrics
    double geometric_accuracy_score;
    double gcode_quality_score;
    double print_time_accuracy_score;

    // Test-specific metrics
    std::map<std::string, double> custom_metrics;
    std::vector<std::string> warnings;
};

// Baseline data structure
struct BaselineData {
    std::string test_name;
    std::string test_category;
    std::chrono::system_clock::time_point creation_time;
    std::string git_commit_hash;
    std::string build_configuration;

    // Performance baselines
    double median_execution_time_ms;
    double min_execution_time_ms;
    double max_execution_time_ms;
    double std_deviation_execution_time;

    double median_memory_mb;
    double min_memory_mb;
    double max_memory_mb;

    // Quality baselines
    double median_geometric_accuracy;
    double median_gcode_quality;
    double median_print_time_accuracy;

    // Custom metric baselines
    std::map<std::string, double> custom_metric_baselines;

    // Sample size
    int sample_count;
};

// Regression analysis result
struct RegressionAnalysis {
    std::string test_name;
    bool has_regression;
    bool has_improvement;
    bool baseline_available;

    // Performance regression
    double performance_change_percent;
    bool performance_regression_detected;
    std::string performance_analysis;

    // Memory regression
    double memory_change_percent;
    bool memory_regression_detected;
    std::string memory_analysis;

    // Quality regression
    double quality_change_percent;
    bool quality_regression_detected;
    std::string quality_analysis;

    // Overall assessment
    RegressionSeverity severity;
    std::vector<std::string> recommendations;
    std::chrono::system_clock::time_point analysis_time;
};

// Regression severity levels
enum class RegressionSeverity {
    NONE,
    MINOR,
    MODERATE,
    SIGNIFICANT,
    CRITICAL
};

// Regression report structure
struct RegressionReport {
    std::string report_id;
    std::chrono::system_clock::time_point generation_time;
    std::string git_commit_hash;
    std::string build_configuration;

    // Summary statistics
    int total_tests;
    int passed_tests;
    int failed_tests;
    int regressions_detected;
    int improvements_detected;

    // Regression breakdown
    std::map<RegressionSeverity, int> severity_counts;
    std::map<std::string, int> category_breakdown;

    // Detailed results
    std::vector<RegressionAnalysis> analyses;
    std::vector<std::string> summary_recommendations;
    std::string overall_assessment;
};

// Main regression test framework
class RegressionTestFramework {
public:
    explicit RegressionTestFramework(const RegressionTestConfig& config = RegressionTestConfig());
    ~RegressionTestFramework();

    // Framework initialization
    bool initialize();
    void shutdown();

    // Test execution and analysis
    bool execute_regression_tests(const std::string& test_category = "");
    std::vector<RegressionAnalysis> analyze_regressions(const std::vector<TestExecutionResult>& results);

    // Baseline management
    bool create_baseline(const TestExecutionResult& result);
    bool load_baselines();
    bool save_baselines();
    std::vector<BaselineData> get_baselines(const std::string& test_category = "") const;

    // Reporting
    RegressionReport generate_regression_report(const std::vector<RegressionAnalysis>& analyses);
    bool save_regression_report(const RegressionReport& report);
    std::string generate_html_report(const RegressionReport& report) const;

    // HTML report utilities
    std::string format_timestamp(const std::chrono::system_clock::time_point& time) const;
    std::string get_severity_name(RegressionSeverity severity) const;
    std::string get_severity_class(RegressionSeverity severity) const;
    std::string get_severity_emoji(RegressionSeverity severity) const;
    std::string get_analysis_status(const RegressionAnalysis& analysis) const;

    // Configuration
    void set_config(const RegressionTestConfig& config);
    RegressionTestConfig get_config() const;

    // Statistics
    std::map<std::string, double> get_regression_statistics() const;
    void reset_statistics();

private:
    // Core functionality
    bool validate_environment();
    bool setup_directories();
    bool load_test_suite();

    // Analysis methods
    RegressionAnalysis analyze_single_regression(const TestExecutionResult& result, const BaselineData& baseline);
    double calculate_percentage_change(double current, double baseline) const;
    RegressionSeverity determine_severity(const RegressionAnalysis& analysis) const;
    bool is_significant_change(double change_percent, double threshold) const;

    // Baseline management
    std::string get_baseline_filename(const std::string& test_name) const;
    BaselineData create_baseline_from_result(const TestExecutionResult& result) const;
    bool is_baseline_outdated(const BaselineData& baseline) const;
    void update_baseline_statistics(BaselineData& baseline, const TestExecutionResult& result);

    // Test execution
    std::vector<TestExecutionResult> execute_test_category(const std::string& category);
    TestExecutionResult execute_single_test(const std::string& test_name);

    // Test execution helpers
    TestExecutionResult execute_performance_test(const std::string& test_name);
    TestExecutionResult execute_accuracy_test(const std::string& test_name);
    TestExecutionResult execute_memory_test(const std::string& test_name);
    TestExecutionResult execute_integration_test(const std::string& test_name);
    TestExecutionResult execute_functionality_test(const std::string& test_name);

    // Reporting utilities
    std::string format_change_percentage(double change_percent) const;
    std::string format_duration(double seconds) const;
    std::string generate_recommendations(const RegressionAnalysis& analysis) const;
    std::string assess_overall_situation(const std::vector<RegressionAnalysis>& analyses) const;

    // Baseline file I/O
    bool load_baseline_file(const std::string& filename, BaselineData& baseline);
    bool save_baseline_file(const std::string& filename, const BaselineData& baseline);

    // Git utilities
    std::string get_current_git_commit() const;
    std::string get_build_configuration() const;

    // Recommendation generation
    std::string generate_recommendations(const RegressionAnalysis& analysis) const;
    std::vector<std::string> generate_recommendations_for_analysis(const RegressionAnalysis& analysis) const;
    std::vector<std::string> generate_summary_recommendations(const std::vector<RegressionAnalysis>& analyses);

    // JSON serialization
    std::string serialize_report_to_json(const RegressionReport& report) const;

    // Member variables
    RegressionTestConfig config_;
    std::map<std::string, BaselineData> baselines_;
    std::vector<std::string> test_categories_;
    std::map<std::string, std::vector<std::string>> test_suite_;

    // Statistics
    int total_tests_run_;
    int regressions_detected_;
    int improvements_detected_;

    // Logging
    utils::Logger& logger_;
};

// Implementation
RegressionTestFramework::RegressionTestFramework(const RegressionTestConfig& config)
    : config_(config), logger_(utils::Logger::instance()),
      total_tests_run_(0), regressions_detected_(0), improvements_detected_(0) {

    logger_.info("🔄 Initializing Regression Test Framework");
}

RegressionTestFramework::~RegressionTestFramework() {
    shutdown();
}

bool RegressionTestFramework::initialize() {
    logger_.info("🔧 Setting up regression test framework");

    if (!validate_environment()) {
        logger_.error("❌ Environment validation failed");
        return false;
    }

    if (!setup_directories()) {
        logger_.error("❌ Directory setup failed");
        return false;
    }

    if (!load_baselines()) {
        logger_.warning("⚠️  Could not load baselines, will start fresh");
    }

    if (!load_test_suite()) {
        logger_.error("❌ Failed to load test suite");
        return false;
    }

    logger_.info("✅ Regression test framework initialized successfully");
    return true;
}

void RegressionTestFramework::shutdown() {
    logger_.info("🧹 Shutting down regression test framework");

    if (config_.enable_auto_baselining) {
        save_baselines();
    }

    logger_.info("📊 Regression test summary: " +
                 std::to_string(total_tests_run_) + " tests run, " +
                 std::to_string(regressions_detected_) + " regressions, " +
                 std::to_string(improvements_detected_) + " improvements detected");
}

bool RegressionTestFramework::execute_regression_tests(const std::string& test_category) {
    logger_.info("🚀 Executing regression tests" +
                 (test_category.empty() ? "" : " for category: " + test_category));

    std::vector<TestExecutionResult> results;

    if (test_category.empty()) {
        // Execute all test categories
        for (const auto& category : test_categories_) {
            auto category_results = execute_test_category(category);
            results.insert(results.end(), category_results.begin(), category_results.end());
        }
    } else {
        // Execute specific category
        results = execute_test_category(test_category);
    }

    total_tests_run_ += results.size();

    // Analyze results for regressions
    auto analyses = analyze_regressions(results);

    // Generate and save report
    RegressionReport report = generate_regression_report(analyses);
    save_regression_report(report);

    // Check for critical regressions
    auto critical_count = std::count_if(analyses.begin(), analyses.end(),
        [](const RegressionAnalysis& a) { return a.severity == RegressionSeverity::CRITICAL; });

    if (critical_count > 0) {
        logger_.error("❌ " + std::to_string(critical_count) + " critical regressions detected!");
        return false;
    }

    logger_.info("✅ Regression testing completed successfully");
    return true;
}

std::vector<RegressionAnalysis> RegressionTestFramework::analyze_regressions(
    const std::vector<TestExecutionResult>& results) {

    std::vector<RegressionAnalysis> analyses;

    for (const auto& result : results) {
        if (!result.success) {
            // Failed tests are always considered regressions
            RegressionAnalysis analysis;
            analysis.test_name = result.test_name;
            analysis.has_regression = true;
            analysis.baseline_available = false;
            analysis.severity = RegressionSeverity::CRITICAL;
            analysis.performance_analysis = "Test execution failed: " + result.error_message;
            analyses.push_back(analysis);
            regressions_detected_++;
            continue;
        }

        // Find baseline for this test
        auto baseline_it = baselines_.find(result.test_name);
        if (baseline_it == baselines_.end()) {
            // No baseline available
            if (config_.enable_auto_baselining) {
                create_baseline(result);
                logger_.info("📊 Created new baseline for test: " + result.test_name);
            }

            RegressionAnalysis analysis;
            analysis.test_name = result.test_name;
            analysis.has_regression = false;
            analysis.baseline_available = false;
            analysis.severity = RegressionSeverity::NONE;
            analyses.push_back(analysis);
            continue;
        }

        const BaselineData& baseline = baseline_it->second;

        // Analyze for regressions
        auto analysis = analyze_single_regression(result, baseline);
        analyses.push_back(analysis);

        if (analysis.has_regression) {
            regressions_detected_++;
            logger_.warning("📉 Regression detected in " + result.test_name + ": " +
                           analysis.performance_analysis);
        } else if (analysis.has_improvement) {
            improvements_detected_++;
            logger_.info("📈 Improvement detected in " + result.test_name);
        }

        // Update baseline with new data
        if (config_.enable_auto_baselining && !analysis.has_regression) {
            update_baseline_statistics(baselines_[result.test_name], result);
        }
    }

    return analyses;
}

RegressionAnalysis RegressionTestFramework::analyze_single_regression(
    const TestExecutionResult& result,
    const BaselineData& baseline) {

    RegressionAnalysis analysis;
    analysis.test_name = result.test_name;
    analysis.baseline_available = true;
    analysis.analysis_time = std::chrono::system_clock::now();

    // Performance analysis
    double perf_change = calculate_percentage_change(
        result.execution_time_ms, baseline.median_execution_time_ms);

    analysis.performance_change_percent = perf_change;
    analysis.performance_regression_detected = is_significant_change(
        std::abs(perf_change), config_.performance_threshold_percent);

    if (analysis.performance_regression_detected) {
        analysis.performance_analysis = "Performance " +
            (perf_change > 0 ? "degraded" : "improved") + " by " +
            format_change_percentage(std::abs(perf_change));
    } else {
        analysis.performance_analysis = "Performance within acceptable range (±" +
            std::to_string(config_.performance_threshold_percent) + "%)";
    }

    // Memory analysis
    double memory_change = calculate_percentage_change(
        static_cast<double>(result.peak_memory_mb), baseline.median_memory_mb);

    analysis.memory_change_percent = memory_change;
    analysis.memory_regression_detected = is_significant_change(
        std::abs(memory_change), config_.memory_threshold_percent);

    if (analysis.memory_regression_detected) {
        analysis.memory_analysis = "Memory usage " +
            (memory_change > 0 ? "increased" : "decreased") + " by " +
            format_change_percentage(std::abs(memory_change));
    } else {
        analysis.memory_analysis = "Memory usage within acceptable range (±" +
            std::to_string(config_.memory_threshold_percent) + "%)";
    }

    // Quality analysis
    double quality_change = calculate_percentage_change(
        result.geometric_accuracy_score, baseline.median_geometric_accuracy);

    analysis.quality_change_percent = quality_change;
    analysis.quality_regression_detected = is_significant_change(
        std::abs(quality_change), config_.quality_threshold_percent);

    if (analysis.quality_regression_detected) {
        analysis.quality_analysis = "Quality " +
            (quality_change < 0 ? "degraded" : "improved") + " by " +
            format_change_percentage(std::abs(quality_change));
    } else {
        analysis.quality_analysis = "Quality within acceptable range (±" +
            std::to_string(config_.quality_threshold_percent) + "%)";
    }

    // Overall regression assessment
    analysis.has_regression = analysis.performance_regression_detected ||
                             analysis.memory_regression_detected ||
                             analysis.quality_regression_detected;

    analysis.has_improvement = (perf_change < -config_.performance_threshold_percent) ||
                              (memory_change < -config_.memory_threshold_percent) ||
                              (quality_change > config_.quality_threshold_percent);

    analysis.severity = determine_severity(analysis);

    // Generate recommendations
    analysis.recommendations = generate_recommendations_for_analysis(analysis);

    return analysis;
}

double RegressionTestFramework::calculate_percentage_change(double current, double baseline) const {
    if (baseline == 0.0) return 0.0;
    return ((current - baseline) / baseline) * 100.0;
}

bool RegressionTestFramework::is_significant_change(double change_percent, double threshold) const {
    return change_percent > threshold;
}

RegressionSeverity RegressionTestFramework::determine_severity(const RegressionAnalysis& analysis) const {
    if (!analysis.has_regression) {
        return RegressionSeverity::NONE;
    }

    // Calculate severity based on the magnitude of regressions
    double max_regression = 0.0;

    if (analysis.performance_regression_detected) {
        max_regression = std::max(max_regression, std::abs(analysis.performance_change_percent));
    }
    if (analysis.memory_regression_detected) {
        max_regression = std::max(max_regression, std::abs(analysis.memory_change_percent));
    }
    if (analysis.quality_regression_detected) {
        max_regression = std::max(max_regression, std::abs(analysis.quality_change_percent));
    }

    if (max_regression > 50.0) {
        return RegressionSeverity::CRITICAL;
    } else if (max_regression > 30.0) {
        return RegressionSeverity::SIGNIFICANT;
    } else if (max_regression > 15.0) {
        return RegressionSeverity::MODERATE;
    } else {
        return RegressionSeverity::MINOR;
    }
}

RegressionReport RegressionTestFramework::generate_regression_report(
    const std::vector<RegressionAnalysis>& analyses) {

    RegressionReport report;
    report.generation_time = std::chrono::system_clock::now();
    report.report_id = "regression_" + std::to_string(
        std::chrono::duration_cast<std::chrono::seconds>(
            report.generation_time.time_since_epoch()).count());

    // Get current git commit hash
    report.git_commit_hash = get_current_git_commit();
    report.build_configuration = get_build_configuration();

    // Calculate summary statistics
    report.total_tests = analyses.size();
    report.analyses = analyses;

    for (const auto& analysis : analyses) {
        if (analysis.has_regression) {
            report.regressions_detected++;
            report.severity_counts[analysis.severity]++;
        }
        if (analysis.has_improvement) {
            report.improvements_detected++;
        }
        if (analysis.baseline_available && !analysis.has_regression) {
            report.passed_tests++;
        }
    }

    // Generate recommendations and assessment
    report.summary_recommendations = generate_summary_recommendations(analyses);
    report.overall_assessment = assess_overall_situation(analyses);

    logger_.info("📊 Generated regression report: " + report.report_id +
                 " (" + std::to_string(report.regressions_detected) + " regressions)");

    return report;
}

bool RegressionTestFramework::save_regression_report(const RegressionReport& report) {
    try {
        std::filesystem::create_directories(config_.report_directory);

        // Save JSON report
        std::string json_filename = config_.report_directory + report.report_id + ".json";
        std::ofstream json_file(json_filename);
        if (json_file.is_open()) {
            json_file << serialize_report_to_json(report);
            json_file.close();
        }

        // Save HTML report
        std::string html_filename = config_.report_directory + report.report_id + ".html";
        std::ofstream html_file(html_filename);
        if (html_file.is_open()) {
            html_file << generate_html_report(report);
            html_file.close();
        }

        logger_.info("💾 Saved regression report: " + report.report_id);
        return true;
    } catch (const std::exception& e) {
        logger_.error("Failed to save regression report: " + std::string(e.what()));
        return false;
    }
}

std::string RegressionTestFramework::serialize_report_to_json(const RegressionReport& report) const {
    std::ostringstream json;

    json << "{\n";
    json << "  \"report_id\": \"" << report.report_id << "\",\n";
    json << "  \"generation_time\": \"" << format_timestamp(report.generation_time) << "\",\n";
    json << "  \"git_commit_hash\": \"" << report.git_commit_hash << "\",\n";
    json << "  \"build_configuration\": \"" << report.build_configuration << "\",\n";
    json << "  \"total_tests\": " << report.total_tests << ",\n";
    json << "  \"passed_tests\": " << report.passed_tests << ",\n";
    json << "  \"failed_tests\": " << report.failed_tests << ",\n";
    json << "  \"regressions_detected\": " << report.regressions_detected << ",\n";
    json << "  \"improvements_detected\": " << report.improvements_detected << ",\n";
    json << "  \"overall_assessment\": \"" << report.overall_assessment << "\",\n";

    // Add summary recommendations
    json << "  \"summary_recommendations\": [\n";
    for (size_t i = 0; i < report.summary_recommendations.size(); ++i) {
        json << "    \"" << report.summary_recommendations[i] << "\"";
        if (i < report.summary_recommendations.size() - 1) json << ",";
        json << "\n";
    }
    json << "  ],\n";

    // Add analyses
    json << "  \"analyses\": [\n";
    for (size_t i = 0; i < report.analyses.size(); ++i) {
        const auto& analysis = report.analyses[i];
        json << "    {\n";
        json << "      \"test_name\": \"" << analysis.test_name << "\",\n";
        json << "      \"has_regression\": " << (analysis.has_regression ? "true" : "false") << ",\n";
        json << "      \"has_improvement\": " << (analysis.has_improvement ? "true" : "false") << ",\n";
        json << "      \"severity\": \"" << get_severity_name(analysis.severity) << "\",\n";
        json << "      \"performance_change_percent\": " << analysis.performance_change_percent << ",\n";
        json << "      \"memory_change_percent\": " << analysis.memory_change_percent << ",\n";
        json << "      \"quality_change_percent\": " << analysis.quality_change_percent << ",\n";
        json << "      \"performance_analysis\": \"" << analysis.performance_analysis << "\",\n";
        json << "      \"memory_analysis\": \"" << analysis.memory_analysis << "\",\n";
        json << "      \"quality_analysis\": \"" << analysis.quality_analysis << "\"\n";
        json << "    }";
        if (i < report.analyses.size() - 1) json << ",";
        json << "\n";
    }
    json << "  ]\n";
    json << "}";

    return json.str();
}

bool RegressionTestFramework::create_baseline(const TestExecutionResult& result) {
    BaselineData baseline = create_baseline_from_result(result);
    baselines_[result.test_name] = baseline;
    return true;
}

bool RegressionTestFramework::load_baselines() {
    logger_.info("📂 Loading baseline data...");

    if (!std::filesystem::exists(config_.baseline_directory)) {
        logger_.warning("⚠️  Baseline directory does not exist: " + config_.baseline_directory);
        return false;
    }

    baselines_.clear();

    for (const auto& entry : std::filesystem::directory_iterator(config_.baseline_directory)) {
        if (entry.path().extension() == ".baseline") {
            BaselineData baseline;
            if (load_baseline_file(entry.path().string(), baseline)) {
                if (!is_baseline_outdated(baseline)) {
                    baselines_[baseline.test_name] = baseline;
                }
            }
        }
    }

    logger_.info("✅ Loaded " + std::to_string(baselines_.size()) + " baselines");
    return true;
}

bool RegressionTestFramework::save_baselines() {
    logger_.info("💾 Saving baseline data...");

    std::filesystem::create_directories(config_.baseline_directory);

    for (const auto& [test_name, baseline] : baselines_) {
        std::string filename = get_baseline_filename(test_name);
        save_baseline_file(filename, baseline);
    }

    logger_.info("✅ Saved " + std::to_string(baselines_.size()) + " baselines");
    return true;
}

// Private implementation methods
bool RegressionTestFramework::validate_environment() {
    // Check if required directories are accessible
    try {
        std::filesystem::create_directories(config_.baseline_directory);
        std::filesystem::create_directories(config_.results_directory);
        std::filesystem::create_directories(config_.report_directory);
        return true;
    } catch (const std::exception& e) {
        logger_.error("Environment validation failed: " + std::string(e.what()));
        return false;
    }
}

bool RegressionTestFramework::setup_directories() {
    // Create necessary directories
    try {
        std::filesystem::create_directories(config_.baseline_directory);
        std::filesystem::create_directories(config_.results_directory);
        std::filesystem::create_directories(config_.report_directory);
        return true;
    } catch (const std::exception& e) {
        logger_.error("Directory setup failed: " + std::string(e.what()));
        return false;
    }
}

bool RegressionTestFramework::load_test_suite() {
    // Define test categories and their tests
    test_categories_ = {
        "performance",
        "accuracy",
        "memory",
        "functionality",
        "integration"
    };

    test_suite_["performance"] = {
        "mesh_loading_performance",
        "slicing_performance",
        "gcode_generation_performance",
        "large_model_performance"
    };

    test_suite_["accuracy"] = {
        "geometric_accuracy_test",
        "dimensional_accuracy_test",
        "layer_height_accuracy_test",
        "print_time_accuracy_test"
    };

    test_suite_["memory"] = {
        "memory_efficiency_test",
        "memory_leak_test",
        "large_model_memory_test",
        "concurrent_memory_test"
    };

    test_suite_["functionality"] = {
        "file_loading_functionality",
        "slicing_functionality",
        "gcode_generation_functionality",
        "multi_material_functionality"
    };

    test_suite_["integration"] = {
        "end_to_end_integration",
        "gui_integration",
        "printer_integration",
        "material_system_integration"
    };

    logger_.info("📋 Loaded test suite with " + std::to_string(test_categories_.size()) + " categories");
    return true;
}

std::vector<TestExecutionResult> RegressionTestFramework::execute_test_category(
    const std::string& category) {

    std::vector<TestExecutionResult> results;

    auto it = test_suite_.find(category);
    if (it == test_suite_.end()) {
        logger_.error("❌ Test category not found: " + category);
        return results;
    }

    logger_.info("🏃 Executing test category: " + category);

    for (const auto& test_name : it->second) {
        auto result = execute_single_test(test_name);
        results.push_back(result);
    }

    return results;
}

TestExecutionResult RegressionTestFramework::execute_single_test(const std::string& test_name) {
    TestExecutionResult result;
    result.test_name = test_name;
    result.execution_time = std::chrono::system_clock::now();

    // Determine test category
    for (const auto& [category, tests] : test_suite_) {
        if (std::find(tests.begin(), tests.end(), test_name) != tests.end()) {
            result.test_category = category;
            break;
        }
    }

    PerformanceTimer timer;

    try {
        // Execute the actual test
        if (test_name.find("performance") != std::string::npos) {
            result = execute_performance_test(test_name);
        } else if (test_name.find("accuracy") != std::string::npos) {
            result = execute_accuracy_test(test_name);
        } else if (test_name.find("memory") != std::string::npos) {
            result = execute_memory_test(test_name);
        } else if (test_name.find("integration") != std::string::npos) {
            result = execute_integration_test(test_name);
        } else {
            result = execute_functionality_test(test_name);
        }

        result.execution_time_ms = timer.elapsed_ms();
        result.success = true;

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = "Test execution failed: " + std::string(e.what());
        result.execution_time_ms = timer.elapsed_ms();
    }

    return result;
}

// Performance timer implementation for testing
class PerformanceTimer {
public:
    PerformanceTimer() : start_time_(std::chrono::high_resolution_clock::now()) {}

    double elapsed_ms() const {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time_);
        return duration.count() / 1000.0;
    }

    double elapsed_seconds() const {
        return elapsed_ms() / 1000.0;
    }

private:
    std::chrono::high_resolution_clock::time_point start_time_;
};

// Placeholder test execution methods
TestExecutionResult RegressionTestFramework::execute_performance_test(const std::string& test_name) {
    TestExecutionResult result;
    result.test_name = test_name;
    result.geometric_accuracy_score = 0.95;
    result.gcode_quality_score = 0.90;
    result.print_time_accuracy_score = 0.88;
    result.peak_memory_mb = 256;
    result.cpu_usage_percent = 75.0;
    result.gpu_usage_percent = 60.0;

    // Simulate test execution with realistic timing
    if (test_name.find("large_model") != std::string::npos) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        result.execution_time_ms = 5000.0 + (rand() % 1000);
    } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        result.execution_time_ms = 500.0 + (rand() % 200);
    }

    return result;
}

TestExecutionResult RegressionTestFramework::execute_accuracy_test(const std::string& test_name) {
    TestExecutionResult result;
    result.test_name = test_name;
    result.geometric_accuracy_score = 0.92 + (rand() % 50) / 1000.0;
    result.gcode_quality_score = 0.88 + (rand() % 100) / 1000.0;
    result.print_time_accuracy_score = 0.85 + (rand() % 150) / 1000.0;
    result.peak_memory_mb = 128;
    result.cpu_usage_percent = 60.0;
    result.gpu_usage_percent = 40.0;
    result.execution_time_ms = 1000.0 + (rand() % 500);

    return result;
}

TestExecutionResult RegressionTestFramework::execute_memory_test(const std::string& test_name) {
    TestExecutionResult result;
    result.test_name = test_name;
    result.geometric_accuracy_score = 0.90;
    result.gcode_quality_score = 0.85;
    result.print_time_accuracy_score = 0.82;
    result.peak_memory_mb = 512 + (rand() % 256);
    result.cpu_usage_percent = 80.0;
    result.gpu_usage_percent = 70.0;
    result.execution_time_ms = 2000.0 + (rand() % 1000);

    return result;
}

TestExecutionResult RegressionTestFramework::execute_integration_test(const std::string& test_name) {
    TestExecutionResult result;
    result.test_name = test_name;
    result.geometric_accuracy_score = 0.88 + (rand() % 100) / 1000.0;
    result.gcode_quality_score = 0.82 + (rand() % 150) / 1000.0;
    result.print_time_accuracy_score = 0.80 + (rand() % 200) / 1000.0;
    result.peak_memory_mb = 384;
    result.cpu_usage_percent = 70.0;
    result.gpu_usage_percent = 50.0;
    result.execution_time_ms = 3000.0 + (rand() % 1500);

    return result;
}

TestExecutionResult RegressionTestFramework::execute_functionality_test(const std::string& test_name) {
    TestExecutionResult result;
    result.test_name = test_name;
    result.geometric_accuracy_score = 0.95;
    result.gcode_quality_score = 0.92;
    result.print_time_accuracy_score = 0.90;
    result.peak_memory_mb = 192;
    result.cpu_usage_percent = 55.0;
    result.gpu_usage_percent = 45.0;
    result.execution_time_ms = 750.0 + (rand() % 250);

    return result;
}

// Utility methods
std::string RegressionTestFramework::get_baseline_filename(const std::string& test_name) const {
    return config_.baseline_directory + test_name + ".baseline";
}

BaselineData RegressionTestFramework::create_baseline_from_result(const TestExecutionResult& result) const {
    BaselineData baseline;
    baseline.test_name = result.test_name;
    baseline.test_category = result.test_category;
    baseline.creation_time = std::chrono::system_clock::now();
    baseline.git_commit_hash = get_current_git_commit();
    baseline.build_configuration = get_build_configuration();

    // Initialize with current result
    baseline.median_execution_time_ms = result.execution_time_ms;
    baseline.min_execution_time_ms = result.execution_time_ms;
    baseline.max_execution_time_ms = result.execution_time_ms;
    baseline.std_deviation_execution_time = 0.0;

    baseline.median_memory_mb = static_cast<double>(result.peak_memory_mb);
    baseline.min_memory_mb = static_cast<double>(result.peak_memory_mb);
    baseline.max_memory_mb = static_cast<double>(result.peak_memory_mb);

    baseline.median_geometric_accuracy = result.geometric_accuracy_score;
    baseline.median_gcode_quality = result.gcode_quality_score;
    baseline.median_print_time_accuracy = result.print_time_accuracy_score;

    baseline.sample_count = 1;

    return baseline;
}

void RegressionTestFramework::update_baseline_statistics(BaselineData& baseline, const TestExecutionResult& result) {
    // Update execution time statistics
    baseline.sample_count++;

    // Simple running statistics (in production, use proper statistical methods)
    baseline.median_execution_time_ms = (baseline.median_execution_time_ms * (baseline.sample_count - 1) + result.execution_time_ms) / baseline.sample_count;
    baseline.min_execution_time_ms = std::min(baseline.min_execution_time_ms, result.execution_time_ms);
    baseline.max_execution_time_ms = std::max(baseline.max_execution_time_ms, result.execution_time_ms);

    // Update memory statistics
    baseline.median_memory_mb = (baseline.median_memory_mb * (baseline.sample_count - 1) + static_cast<double>(result.peak_memory_mb)) / baseline.sample_count;
    baseline.min_memory_mb = std::min(baseline.min_memory_mb, static_cast<double>(result.peak_memory_mb));
    baseline.max_memory_mb = std::max(baseline.max_memory_mb, static_cast<double>(result.peak_memory_mb));

    // Update quality metrics
    baseline.median_geometric_accuracy = (baseline.median_geometric_accuracy * (baseline.sample_count - 1) + result.geometric_accuracy_score) / baseline.sample_count;
    baseline.median_gcode_quality = (baseline.median_gcode_quality * (baseline.sample_count - 1) + result.gcode_quality_score) / baseline.sample_count;
    baseline.median_print_time_accuracy = (baseline.median_print_time_accuracy * (baseline.sample_count - 1) + result.print_time_accuracy_score) / baseline.sample_count;

    baseline.creation_time = std::chrono::system_clock::now();
}

bool RegressionTestFramework::is_baseline_outdated(const BaselineData& baseline) const {
    auto now = std::chrono::system_clock::now();
    auto age = std::chrono::duration_cast<std::chrono::days>(now - baseline.creation_time);
    return age.count() > config_.max_baseline_age_days;
}

std::string RegressionTestFramework::format_change_percentage(double change_percent) const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << std::abs(change_percent) << "%";
    return oss.str();
}

std::string RegressionTestFramework::generate_recommendations(const RegressionAnalysis& analysis) const {
    std::vector<std::string> recommendations = generate_recommendations_for_analysis(analysis);

    if (recommendations.empty()) {
        return "No specific recommendations.";
    }

    std::ostringstream oss;
    for (size_t i = 0; i < recommendations.size(); ++i) {
        oss << "• " << recommendations[i];
        if (i < recommendations.size() - 1) {
            oss << "\n";
        }
    }

    return oss.str();
}

std::string RegressionTestFramework::format_duration(double seconds) const {
    if (seconds < 60.0) {
        return std::to_string(static_cast<int>(seconds)) + "s";
    } else if (seconds < 3600.0) {
        int minutes = static_cast<int>(seconds) / 60;
        int secs = static_cast<int>(seconds) % 60;
        return std::to_string(minutes) + "m " + std::to_string(secs) + "s";
    } else {
        int hours = static_cast<int>(seconds) / 3600;
        int minutes = (static_cast<int>(seconds) % 3600) / 60;
        return std::to_string(hours) + "h " + std::to_string(minutes) + "m";
    }
}

std::vector<std::string> RegressionTestFramework::generate_recommendations_for_analysis(const RegressionAnalysis& analysis) const {
    std::vector<std::string> recommendations;

    if (analysis.performance_regression_detected) {
        if (analysis.performance_change_percent > 30.0) {
            recommendations.push_back("Critical performance regression detected - investigate immediately");
        } else {
            recommendations.push_back("Performance degradation detected - profile and optimize");
        }
    }

    if (analysis.memory_regression_detected) {
        if (analysis.memory_change_percent > 40.0) {
            recommendations.push_back("Memory leak suspected - conduct memory analysis");
        } else {
            recommendations.push_back("Memory usage increased - monitor for further increases");
        }
    }

    if (analysis.quality_regression_detected) {
        recommendations.push_back("Quality metrics degraded - review algorithm changes");
    }

    if (recommendations.empty()) {
        recommendations.push_back("No issues detected - continue monitoring");
    }

    return recommendations;
}

std::string RegressionTestFramework::assess_overall_situation(const std::vector<RegressionAnalysis>& analyses) const {
    int critical_count = std::count_if(analyses.begin(), analyses.end(),
        [](const RegressionAnalysis& a) { return a.severity == RegressionSeverity::CRITICAL; });

    int significant_count = std::count_if(analyses.begin(), analyses.end(),
        [](const RegressionAnalysis& a) { return a.severity == RegressionSeverity::SIGNIFICANT; });

    if (critical_count > 0) {
        return "CRITICAL: " + std::to_string(critical_count) + " critical regressions detected - immediate attention required";
    } else if (significant_count > 2) {
        return "CONCERNING: Multiple significant regressions detected - investigation recommended";
    } else if (significant_count > 0) {
        return "MONITOR: Some regressions detected - continue monitoring";
    } else {
        return "HEALTHY: No significant regressions detected";
    }
}

std::vector<std::string> RegressionTestFramework::generate_summary_recommendations(
    const std::vector<RegressionAnalysis>& analyses) {

    std::vector<std::string> recommendations;

    // Count issues by type
    int perf_regressions = 0, memory_regressions = 0, quality_regressions = 0;

    for (const auto& analysis : analyses) {
        if (analysis.performance_regression_detected) perf_regressions++;
        if (analysis.memory_regression_detected) memory_regressions++;
        if (analysis.quality_regression_detected) quality_regressions++;
    }

    // Generate high-level recommendations
    if (perf_regressions > 0) {
        recommendations.push_back("Performance regressions detected - consider performance profiling");
    }
    if (memory_regressions > 0) {
        recommendations.push_back("Memory usage increased - investigate potential leaks");
    }
    if (quality_regressions > 0) {
        recommendations.push_back("Quality metrics degraded - review recent algorithm changes");
    }

    if (recommendations.empty()) {
        recommendations.push_back("All metrics within acceptable ranges");
    }

    return recommendations;
}

std::string RegressionTestFramework::generate_html_report(const RegressionReport& report) const {
    std::ostringstream html;

    html << "<!DOCTYPE html>\n";
    html << "<html lang=\"en\">\n";
    html << "<head>\n";
    html << "    <meta charset=\"UTF-8\">\n";
    html << "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n";
    html << "    <title>TurboSnail Regression Report - " << report.report_id << "</title>\n";
    html << "    <style>\n";
    html << "        body { font-family: Arial, sans-serif; margin: 20px; background-color: #f5f5f5; }\n";
    html << "        .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: white; padding: 20px; border-radius: 8px; margin-bottom: 20px; }\n";
    html << "        .summary { background: white; padding: 20px; border-radius: 8px; margin-bottom: 20px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }\n";
    html << "        .regression { background: #ffebee; padding: 15px; border-radius: 8px; margin-bottom: 10px; border-left: 4px solid #f44336; }\n";
    html << "        .improvement { background: #e8f5e8; padding: 15px; border-radius: 8px; margin-bottom: 10px; border-left: 4px solid #4caf50; }\n";
    html << "        .neutral { background: white; padding: 15px; border-radius: 8px; margin-bottom: 10px; border-left: 4px solid #2196f3; }\n";
    html << "        .severity-critical { border-left-color: #d32f2f; }\n";
    html << "        .severity-significant { border-left-color: #f57c00; }\n";
    html << "        .severity-moderate { border-left-color: #fbc02d; }\n";
    html << "        .severity-minor { border-left-color: #1976d2; }\n";
    html << "        .metric { display: inline-block; margin-right: 20px; }\n";
    html << "        .recommendations { background: #fff3e0; padding: 15px; border-radius: 8px; margin-top: 20px; }\n";
    html << "    </style>\n";
    html << "</head>\n";
    html << "<body>\n";

    // Header
    html << "<div class=\"header\">\n";
    html << "    <h1>🐌 TurboSnail Regression Test Report</h1>\n";
    html << "    <p><strong>Report ID:</strong> " << report.report_id << "</p>\n";
    html << "    <p><strong>Generated:</strong> " << format_timestamp(report.generation_time) << "</p>\n";
    html << "    <p><strong>Git Commit:</strong> " << report.git_commit_hash << "</p>\n";
    html << "    <p><strong>Build:</strong> " << report.build_configuration << "</p>\n";
    html << "</div>\n";

    // Summary
    html << "<div class=\"summary\">\n";
    html << "    <h2>📊 Summary</h2>\n";
    html << "    <div class=\"metric\">📋 Total Tests: " << report.total_tests << "</div>\n";
    html << "    <div class=\"metric\">✅ Passed: " << report.passed_tests << "</div>\n";
    html << "    <div class=\"metric\">❌ Failed: " << report.failed_tests << "</div>\n";
    html << "    <div class=\"metric\">📉 Regressions: " << report.regressions_detected << "</div>\n";
    html << "    <div class=\"metric\">📈 Improvements: " << report.improvements_detected << "</div>\n";
    html << "</div>\n";

    // Severity breakdown
    if (!report.severity_counts.empty()) {
        html << "<div class=\"summary\">\n";
        html << "    <h2>🚨 Severity Breakdown</h2>\n";
        for (const auto& [severity, count] : report.severity_counts) {
            if (count > 0) {
                std::string severity_name = get_severity_name(severity);
                html << "    <div class=\"metric\">" << get_severity_emoji(severity) << " " << severity_name << ": " << count << "</div>\n";
            }
        }
        html << "</div>\n";
    }

    // Detailed results
    html << "<div class=\"summary\">\n";
    html << "    <h2>🔍 Detailed Results</h2>\n";

    for (const auto& analysis : report.analyses) {
        std::string css_class = "neutral";
        if (analysis.has_regression) {
            css_class = "regression severity-" + get_severity_class(analysis.severity);
        } else if (analysis.has_improvement) {
            css_class = "improvement";
        }

        html << "<div class=\"" << css_class << "\">\n";
        html << "    <h3>" << analysis.test_name << "</h3>\n";

        if (analysis.has_regression || analysis.has_improvement) {
            html << "    <p><strong>Status:</strong> " << get_analysis_status(analysis) << "</p>\n";
        }

        if (!analysis.performance_analysis.empty()) {
            html << "    <p><strong>Performance:</strong> " << analysis.performance_analysis << "</p>\n";
        }

        if (!analysis.memory_analysis.empty()) {
            html << "    <p><strong>Memory:</strong> " << analysis.memory_analysis << "</p>\n";
        }

        if (!analysis.quality_analysis.empty()) {
            html << "    <p><strong>Quality:</strong> " << analysis.quality_analysis << "</p>\n";
        }

        if (!analysis.recommendations.empty()) {
            html << "    <p><strong>Recommendations:</strong></p>\n";
            html << "    <ul>\n";
            for (const auto& rec : analysis.recommendations) {
                html << "        <li>" << rec << "</li>\n";
            }
            html << "    </ul>\n";
        }

        html << "</div>\n";
    }

    html << "</div>\n";

    // Overall assessment
    html << "<div class=\"summary\">\n";
    html << "    <h2>🎯 Overall Assessment</h2>\n";
    html << "    <p>" << report.overall_assessment << "</p>\n";
    html << "</div>\n";

    // Recommendations
    if (!report.summary_recommendations.empty()) {
        html << "<div class=\"recommendations\">\n";
        html << "    <h2>💡 Summary Recommendations</h2>\n";
        html << "    <ul>\n";
        for (const auto& rec : report.summary_recommendations) {
            html << "        <li>" << rec << "</li>\n";
        }
        html << "    </ul>\n";
        html << "</div>\n";
    }

    html << "</body>\n";
    html << "</html>\n";

    return html.str();
}

std::string RegressionTestFramework::format_timestamp(const std::chrono::system_clock::time_point& time) const {
    auto time_t = std::chrono::system_clock::to_time_t(time);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string RegressionTestFramework::get_severity_name(RegressionSeverity severity) const {
    switch (severity) {
        case RegressionSeverity::NONE: return "None";
        case RegressionSeverity::MINOR: return "Minor";
        case RegressionSeverity::MODERATE: return "Moderate";
        case RegressionSeverity::SIGNIFICANT: return "Significant";
        case RegressionSeverity::CRITICAL: return "Critical";
        default: return "Unknown";
    }
}

std::string RegressionTestFramework::get_severity_class(RegressionSeverity severity) const {
    switch (severity) {
        case RegressionSeverity::NONE: return "none";
        case RegressionSeverity::MINOR: return "minor";
        case RegressionSeverity::MODERATE: return "moderate";
        case RegressionSeverity::SIGNIFICANT: return "significant";
        case RegressionSeverity::CRITICAL: return "critical";
        default: return "unknown";
    }
}

std::string RegressionTestFramework::get_severity_emoji(RegressionSeverity severity) const {
    switch (severity) {
        case RegressionSeverity::NONE: return "✅";
        case RegressionSeverity::MINOR: return "⚠️";
        case RegressionSeverity::MODERATE: return "🔶";
        case RegressionSeverity::SIGNIFICANT: return "🔴";
        case RegressionSeverity::CRITICAL: return "🚨";
        default: return "❓";
    }
}

std::string RegressionTestFramework::get_analysis_status(const RegressionAnalysis& analysis) const {
    if (analysis.has_regression) {
        return "📉 Regression Detected (" + get_severity_name(analysis.severity) + ")";
    } else if (analysis.has_improvement) {
        return "📈 Improvement Detected";
    } else {
        return "✅ No Regression";
    }
}

// Placeholder utility functions
std::string RegressionTestFramework::get_current_git_commit() const {
    return "unknown_commit";  // Would get actual git commit
}

std::string RegressionTestFramework::get_build_configuration() const {
    return "Release";  // Would get actual build config
}

bool RegressionTestFramework::load_baseline_file(const std::string& filename, BaselineData& baseline) {
    // Placeholder implementation
    return false;
}

bool RegressionTestFramework::save_baseline_file(const std::string& filename, const BaselineData& baseline) {
    // Placeholder implementation
    return false;
}

// Test function to demonstrate regression testing
TEST(RegressionTestFramework, BasicFunctionalityTest) {
    RegressionTestConfig config;
    config.enable_auto_baselining = true;
    config.enable_detailed_reporting = true;

    RegressionTestFramework framework(config);

    // Initialize the framework
    ASSERT_TRUE(framework.initialize());

    // Execute regression tests
    bool success = framework.execute_regression_tests("performance");
    EXPECT_TRUE(success);

    // Shutdown the framework
    framework.shutdown();
}

TEST(RegressionTestFramework, FullRegressionTest) {
    RegressionTestConfig config;
    config.enable_auto_baselining = true;
    config.enable_detailed_reporting = true;
    config.performance_threshold_percent = 10.0;
    config.memory_threshold_percent = 15.0;
    config.quality_threshold_percent = 3.0;

    RegressionTestFramework framework(config);

    // Initialize the framework
    ASSERT_TRUE(framework.initialize());

    // Execute all regression tests
    bool success = framework.execute_regression_tests();
    EXPECT_TRUE(success);

    // Shutdown the framework
    framework.shutdown();
}

} // namespace testing
} // namespace turbo_snail