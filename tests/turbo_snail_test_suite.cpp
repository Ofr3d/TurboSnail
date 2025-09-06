#include "turbo_snail_test_suite.hpp"
#include "utils/logging.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <chrono>
#include <iomanip>
#include <algorithm>
#include <future>
#include <thread>

namespace turbo_snail {
namespace testing {

TurboSnailTestSuite::TurboSnailTestSuite(const TestConfig& config) : config_(config) {
    // Create output directory
    std::filesystem::create_directories(config_.output_directory);
}

TestSuiteResult TurboSnailTestSuite::run_all_tests() {
    auto& logger = turbo_snail::utils::Logger::instance();
    logger.info("🧪 Starting comprehensive Turbo Snail test suite");
    
    TestSuiteResult suite_result;
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // Run test categories
    if (config_.run_basic_functionality) {
        auto basic_results = run_basic_tests();
        suite_result.total_tests += basic_results.total_tests;
        suite_result.passed_tests += basic_results.passed_tests;
        suite_result.failed_tests += basic_results.failed_tests;
        suite_result.detailed_results.insert(suite_result.detailed_results.end(),
                                            basic_results.detailed_results.begin(),
                                            basic_results.detailed_results.end());
    }
    
    if (config_.run_performance_tests) {
        auto perf_results = run_performance_tests();
        suite_result.total_tests += perf_results.total_tests;
        suite_result.passed_tests += perf_results.passed_tests;
        suite_result.failed_tests += perf_results.failed_tests;
        suite_result.detailed_results.insert(suite_result.detailed_results.end(),
                                            perf_results.detailed_results.begin(),
                                            perf_results.detailed_results.end());
    }
    
    if (config_.run_gpu_tests) {
        auto gpu_results = run_gpu_tests();
        suite_result.total_tests += gpu_results.total_tests;
        suite_result.passed_tests += gpu_results.passed_tests;
        suite_result.failed_tests += gpu_results.failed_tests;
        suite_result.detailed_results.insert(suite_result.detailed_results.end(),
                                           gpu_results.detailed_results.begin(),
                                           gpu_results.detailed_results.end());
    }
    
    if (config_.run_stress_tests) {
        auto stress_results = run_stress_tests();
        suite_result.total_tests += stress_results.total_tests;
        suite_result.passed_tests += stress_results.passed_tests;
        suite_result.failed_tests += stress_results.failed_tests;
        suite_result.detailed_results.insert(suite_result.detailed_results.end(),
                                            stress_results.detailed_results.begin(),
                                            stress_results.detailed_results.end());
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    suite_result.total_execution_time_seconds = 
        std::chrono::duration<double>(end_time - start_time).count();
    
    // Calculate metrics
    suite_result.overall_success_rate = suite_result.total_tests > 0 ? 
        (double)suite_result.passed_tests / suite_result.total_tests * 100.0 : 0.0;
    
    suite_result.all_critical_tests_passed = suite_result.critical_failures.empty();
    
    // Generate summary
    suite_result.summary_report = create_summary_report(suite_result);
    
    logger.info("🎯 Test suite completed: " + std::to_string(suite_result.passed_tests) + 
               "/" + std::to_string(suite_result.total_tests) + " passed (" + 
               std::to_string(suite_result.overall_success_rate) + "%)");
    
    return suite_result;
}

TestSuiteResult TurboSnailTestSuite::run_basic_tests() {
    TestSuiteResult results;
    auto& logger = turbo_snail::utils::Logger::instance();
    
    logger.info("📋 Running basic functionality tests");
    
    // File format loading tests
    std::vector<TestResult> format_tests = {
        test_stl_loading(),
        test_obj_loading(), 
        test_3mf_loading(),
        test_step_loading(),
        test_ply_loading()
    };
    
    // Core functionality tests
    std::vector<TestResult> core_tests = {
        test_basic_slicing(),
        test_gcode_validation(),
        test_advanced_features()
    };
    
    // Combine results
    results.detailed_results.insert(results.detailed_results.end(), 
                                   format_tests.begin(), format_tests.end());
    results.detailed_results.insert(results.detailed_results.end(),
                                   core_tests.begin(), core_tests.end());
    
    // Calculate totals
    for (const auto& result : results.detailed_results) {
        results.total_tests++;
        if (result.status == TestStatus::PASSED) results.passed_tests++;
        else if (result.status == TestStatus::FAILED) results.failed_tests++;
        else if (result.status == TestStatus::SKIPPED) results.skipped_tests++;
    }
    
    return results;
}

TestSuiteResult TurboSnailTestSuite::run_performance_tests() {
    TestSuiteResult results;
    auto& logger = turbo_snail::utils::Logger::instance();
    
    logger.info("⚡ Running performance benchmark tests");
    
    std::vector<TestResult> perf_tests = {
        benchmark_small_model(),
        benchmark_medium_model(),
        benchmark_large_model(),
        benchmark_complex_model()
    };
    
    results.detailed_results = perf_tests;
    
    // Calculate totals
    for (const auto& result : results.detailed_results) {
        results.total_tests++;
        if (result.status == TestStatus::PASSED) results.passed_tests++;
        else if (result.status == TestStatus::FAILED) {
            results.failed_tests++;
            if (result.test_name.find("critical") != std::string::npos) {
                results.critical_failures.push_back(result);
            }
        }
        else if (result.status == TestStatus::SKIPPED) results.skipped_tests++;
    }
    
    return results;
}

TestSuiteResult TurboSnailTestSuite::run_gpu_tests() {
    TestSuiteResult results;
    auto& logger = turbo_snail::utils::Logger::instance();
    
    logger.info("🚀 Running GPU acceleration tests");
    
    std::vector<TestResult> gpu_tests = {
        test_gpu_acceleration()
    };
    
    results.detailed_results = gpu_tests;
    
    // Calculate totals
    for (const auto& result : results.detailed_results) {
        results.total_tests++;
        if (result.status == TestStatus::PASSED) results.passed_tests++;
        else if (result.status == TestStatus::FAILED) results.failed_tests++;
        else if (result.status == TestStatus::SKIPPED) results.skipped_tests++;
    }
    
    return results;
}

TestSuiteResult TurboSnailTestSuite::run_stress_tests() {
    TestSuiteResult results;
    auto& logger = turbo_snail::utils::Logger::instance();
    
    logger.info("💪 Running stress tests");
    
    std::vector<TestResult> stress_tests = {
        stress_test_memory_usage(),
        stress_test_large_triangle_count(),
        stress_test_concurrent_operations()
    };
    
    results.detailed_results = stress_tests;
    
    // Calculate totals
    for (const auto& result : results.detailed_results) {
        results.total_tests++;
        if (result.status == TestStatus::PASSED) results.passed_tests++;
        else if (result.status == TestStatus::FAILED) results.failed_tests++;
        else if (result.status == TestStatus::SKIPPED) results.skipped_tests++;
    }
    
    return results;
}

// Individual test implementations
TestResult TurboSnailTestSuite::test_stl_loading() {
    return execute_turbo_snail_test("tests/3dbenchy.stl", "STL Loading Test");
}

TestResult TurboSnailTestSuite::test_obj_loading() {
    return execute_turbo_snail_test("tests/trophy-blank.obj", "OBJ Loading Test");
}

TestResult TurboSnailTestSuite::test_3mf_loading() {
    return execute_turbo_snail_test("tests/test_cube.3mf", "3MF Loading Test");
}

TestResult TurboSnailTestSuite::test_step_loading() {
    return execute_turbo_snail_test("tests/404010 Fan v5.step", "STEP Loading Test");
}

TestResult TurboSnailTestSuite::test_ply_loading() {
    return execute_turbo_snail_test("tests/test_pyramid.ply", "PLY Loading Test");
}

TestResult TurboSnailTestSuite::test_basic_slicing() {
    return execute_turbo_snail_test("tests/3dbenchy.stl", "Basic Slicing Test", {"-v"});
}

TestResult TurboSnailTestSuite::test_gpu_acceleration() {
    return execute_turbo_snail_test("tests/3dbenchy.stl", "GPU Acceleration Test", {"--gpu", "-v"});
}

TestResult TurboSnailTestSuite::test_advanced_features() {
    return execute_turbo_snail_test("tests/Dragon_High_Poly.stl", "Advanced Features Test", {"-v", "-l", "0.15"});
}

TestResult TurboSnailTestSuite::test_gcode_validation() {
    auto result = execute_turbo_snail_test("tests/3dbenchy.stl", "G-code Validation Test");
    
    if (result.status == TestStatus::PASSED && !result.output_file.empty()) {
        auto validation_result = GCodeValidator::validate_gcode_file(result.output_file);
        result.generates_valid_gcode = validation_result.is_valid;
        
        if (!validation_result.is_valid) {
            result.status = TestStatus::FAILED;
            result.error_message = "G-code validation failed";
        }
    }
    
    return result;
}

// Performance benchmarks
TestResult TurboSnailTestSuite::benchmark_small_model() {
    return measure_performance([this]() {
        return execute_turbo_snail_test("tests/test_cube.3mf", "Small Model Benchmark");
    });
}

TestResult TurboSnailTestSuite::benchmark_medium_model() {
    return measure_performance([this]() {
        return execute_turbo_snail_test("tests/3dbenchy.stl", "Medium Model Benchmark");
    });
}

TestResult TurboSnailTestSuite::benchmark_large_model() {
    return measure_performance([this]() {
        return execute_turbo_snail_test("tests/Dragon_High_Poly.stl", "Large Model Benchmark");
    });
}

TestResult TurboSnailTestSuite::benchmark_complex_model() {
    return measure_performance([this]() {
        return execute_turbo_snail_test("tests/bighorn-demon-skull-stl.stl", "Complex Model Benchmark");
    });
}

// Stress tests
TestResult TurboSnailTestSuite::stress_test_memory_usage() {
    return execute_turbo_snail_test("tests/large_skull_500mm.stl", "Memory Usage Stress Test", {"-v"});
}

TestResult TurboSnailTestSuite::stress_test_large_triangle_count() {
    return execute_turbo_snail_test("tests/Dragon_High_Poly.stl", "Large Triangle Count Test", {"-v"});
}

TestResult TurboSnailTestSuite::stress_test_concurrent_operations() {
    TestResult result;
    result.test_name = "Concurrent Operations Stress Test";
    
    auto& logger = utils::Logger::instance();
    logger.info("🔄 Running concurrent operations stress test");
    
    try {
        std::vector<std::future<bool>> futures;
        const int num_threads = std::min(4, static_cast<int>(std::thread::hardware_concurrency()));
        
        // Launch multiple turbo-snail operations concurrently
        for (int i = 0; i < num_threads; ++i) {
            futures.push_back(std::async(std::launch::async, [i, this]() {
                try {
                    // Use different test files for each thread to avoid file conflicts
                    std::string test_file = (i % 2 == 0) ? "tests/test_cube.3mf" : "tests/3dbenchy.stl";
                    std::string output_file = "concurrent_test_" + std::to_string(i) + ".gcode";
                    
                    auto test_result = execute_turbo_snail_test(test_file, 
                                                              "Concurrent Thread " + std::to_string(i), 
                                                              {"-o", output_file, "-v"});
                    return test_result.status == TestStatus::PASSED;
                } catch (const std::exception& e) {
                    std::cerr << "Concurrent test exception: " << e.what() << std::endl;
                    return false;
                }
            }));
        }
        
        // Wait for all operations to complete
        bool all_passed = true;
        for (auto& future : futures) {
            if (!future.get()) {
                all_passed = false;
            }
        }
        
        if (all_passed) {
            result.status = TestStatus::PASSED;
            result.error_message = "All " + std::to_string(num_threads) + " concurrent operations completed successfully";
        } else {
            result.status = TestStatus::FAILED;
            result.error_message = "Some concurrent operations failed";
        }
        
    } catch (const std::exception& e) {
        result.status = TestStatus::FAILED;
        result.error_message = "Concurrent test exception: " + std::string(e.what());
    }
    
    return result;
}

// Helper methods
TestResult TurboSnailTestSuite::execute_turbo_snail_test(const std::string& input_file,
                                                        const std::string& test_name,
                                                        const std::vector<std::string>& extra_args) {
    TestResult result;
    result.test_name = test_name;
    result.model_file = input_file;
    result.timestamp = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    
    // Check if input file exists
    if (!std::filesystem::exists(input_file)) {
        result.status = TestStatus::FAILED;
        result.error_message = "Input file does not exist: " + input_file;
        return result;
    }
    
    result.file_loads_successfully = true;
    
    // Generate output filename
    std::string output_file = get_output_path(test_name);
    result.output_file = output_file;
    
    // Build command
    std::string command = "build\\Release\\turbo-snail.exe \"" + input_file + "\" -o \"" + output_file + "\"";
    for (const auto& arg : extra_args) {
        command += " " + arg;
    }
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // Execute command
    int exit_code = std::system(command.c_str());
    
    auto end_time = std::chrono::high_resolution_clock::now();
    result.execution_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
    
    // Check results
    if (exit_code == 0) {
        result.status = TestStatus::PASSED;
        
        // Check if output file was created
        if (std::filesystem::exists(output_file)) {
            result.generates_valid_gcode = true;
            result.gcode_lines = count_gcode_lines(output_file);
        } else {
            result.status = TestStatus::FAILED;
            result.error_message = "Output file was not created";
        }
        
        // Performance check
        result.meets_performance_target = result.execution_time_ms < (config_.max_slicing_time_seconds * 1000.0);
        
        // GPU acceleration check
        result.gpu_acceleration_used = std::find(extra_args.begin(), extra_args.end(), "--gpu") != extra_args.end();
        
    } else {
        result.status = TestStatus::FAILED;
        result.error_message = "Turbo Snail execution failed with exit code: " + std::to_string(exit_code);
    }
    
    return result;
}

TestResult TurboSnailTestSuite::measure_performance(std::function<TestResult()> test_function) {
    auto result = test_function();
    
    // Add performance validation
    if (result.status == TestStatus::PASSED) {
        if (result.execution_time_ms > config_.max_slicing_time_seconds * 1000.0) {
            result.status = TestStatus::FAILED;
            result.error_message = "Performance target not met: " + 
                                  std::to_string(result.execution_time_ms) + "ms > " +
                                  std::to_string(config_.max_slicing_time_seconds * 1000.0) + "ms";
        }
    }
    
    return result;
}

std::string TurboSnailTestSuite::get_output_path(const std::string& test_name) {
    std::string safe_name = test_name;
    std::replace(safe_name.begin(), safe_name.end(), ' ', '_');
    std::replace(safe_name.begin(), safe_name.end(), '/', '_');
    return config_.output_directory + "/" + safe_name + ".gcode";
}

size_t TurboSnailTestSuite::count_gcode_lines(const std::string& gcode_file) {
    std::ifstream file(gcode_file);
    size_t line_count = 0;
    std::string line;
    
    while (std::getline(file, line)) {
        if (!line.empty() && line[0] != ';') { // Skip empty lines and comments
            line_count++;
        }
    }
    
    return line_count;
}

std::string TurboSnailTestSuite::create_summary_report(const TestSuiteResult& results) {
    std::stringstream report;
    
    report << "=== TURBO SNAIL TEST SUITE SUMMARY ===\n";
    report << "Total Tests: " << results.total_tests << "\n";
    report << "Passed: " << results.passed_tests << " (" 
           << std::fixed << std::setprecision(1) << results.overall_success_rate << "%)\n";
    report << "Failed: " << results.failed_tests << "\n";
    report << "Skipped: " << results.skipped_tests << "\n";
    report << "Total Time: " << std::fixed << std::setprecision(2) 
           << results.total_execution_time_seconds << " seconds\n";
    
    if (!results.critical_failures.empty()) {
        report << "\nCRITICAL FAILURES:\n";
        for (const auto& failure : results.critical_failures) {
            report << "- " << failure.test_name << ": " << failure.error_message << "\n";
        }
    }
    
    report << "\nDETAILED RESULTS:\n";
    for (const auto& result : results.detailed_results) {
        std::string status_str;
        switch (result.status) {
            case TestStatus::PASSED: status_str = "PASS"; break;
            case TestStatus::FAILED: status_str = "FAIL"; break;
            case TestStatus::SKIPPED: status_str = "SKIP"; break;
            case TestStatus::ERROR: status_str = "ERROR"; break;
            case TestStatus::TIMEOUT: status_str = "TIMEOUT"; break;
        }
        
        report << "[" << status_str << "] " << result.test_name 
               << " (" << std::fixed << std::setprecision(1) << result.execution_time_ms << "ms)";
        
        if (result.status != TestStatus::PASSED && !result.error_message.empty()) {
            report << " - " << result.error_message;
        }
        
        report << "\n";
    }
    
    return report.str();
}

// G-code validator implementation
GCodeValidator::ValidationResult GCodeValidator::validate_gcode_file(const std::string& file_path) {
    ValidationResult result;
    
    if (!std::filesystem::exists(file_path)) {
        result.errors.push_back("File does not exist: " + file_path);
        return result;
    }
    
    auto lines = parse_gcode_lines(file_path);
    result.total_lines = lines.size();
    
    bool found_header = false;
    bool found_footer = false;
    
    for (const auto& line : lines) {
        if (line.empty() || line[0] == ';') {
            continue; // Skip comments and empty lines
        }
        
        result.total_lines++;
        
        // Check for movement commands
        if (line.find("G0") == 0 || line.find("G1") == 0) {
            result.movement_commands++;
            
            // Check for extrusion
            if (line.find(" E") != std::string::npos) {
                result.extrusion_commands++;
            }
        }
        
        // Check for temperature commands
        if (line.find("M104") == 0 || line.find("M109") == 0 || 
            line.find("M140") == 0 || line.find("M190") == 0) {
            result.temperature_commands++;
            result.has_temperature_control = true;
        }
        
        // Check for header indicators
        if (line.find("G21") == 0 || line.find("G90") == 0 || line.find("M82") == 0) {
            found_header = true;
        }
        
        // Check for footer indicators
        if (line.find("M104 S0") == 0 || line.find("M140 S0") == 0 || line.find("M84") == 0) {
            found_footer = true;
        }
        
        // Basic command validation
        if (!validate_gcode_command(line)) {
            result.errors.push_back("Invalid G-code command: " + line);
        }
    }
    
    result.has_proper_header = found_header;
    result.has_proper_footer = found_footer;
    
    // Validation checks
    if (result.movement_commands == 0) {
        result.errors.push_back("No movement commands found");
    }
    
    if (result.extrusion_commands == 0) {
        result.warnings.push_back("No extrusion commands found");
    }
    
    if (!result.has_temperature_control) {
        result.warnings.push_back("No temperature control commands found");
    }
    
    result.is_valid = result.errors.empty();
    
    return result;
}

std::vector<std::string> GCodeValidator::parse_gcode_lines(const std::string& file_path) {
    std::vector<std::string> lines;
    std::ifstream file(file_path);
    std::string line;
    
    while (std::getline(file, line)) {
        // Trim whitespace
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);
        
        if (!line.empty()) {
            lines.push_back(line);
        }
    }
    
    return lines;
}

bool GCodeValidator::validate_gcode_command(const std::string& line) {
    if (line.empty() || line[0] == ';') {
        return true; // Comments are always valid
    }
    
    // Basic G-code command validation
    char first_char = std::toupper(line[0]);
    if (first_char == 'G' || first_char == 'M' || first_char == 'T') {
        return true; // Basic command format
    }
    
    return false; // Unknown command format
}

void TurboSnailTestSuite::generate_html_report(const TestSuiteResult& results) {
    std::string filename = config_.output_directory + "/test_report.html";
    std::ofstream html(filename);
    
    html << "<!DOCTYPE html>\n<html>\n<head>\n";
    html << "<title>Turbo Snail Test Report</title>\n";
    html << "<style>\n";
    html << "body { font-family: Arial, sans-serif; margin: 40px; }\n";
    html << ".pass { color: green; }\n";
    html << ".fail { color: red; }\n";
    html << ".skip { color: orange; }\n";
    html << "table { border-collapse: collapse; width: 100%; }\n";
    html << "th, td { border: 1px solid #ddd; padding: 8px; text-align: left; }\n";
    html << "th { background-color: #f2f2f2; }\n";
    html << "</style>\n";
    html << "</head>\n<body>\n";
    
    html << "<h1>Turbo Snail Test Report</h1>\n";
    html << "<h2>Summary</h2>\n";
    html << "<p>Total Tests: " << results.total_tests << "</p>\n";
    html << "<p>Passed: <span class='pass'>" << results.passed_tests << "</span></p>\n";
    html << "<p>Failed: <span class='fail'>" << results.failed_tests << "</span></p>\n";
    html << "<p>Success Rate: " << std::fixed << std::setprecision(1) 
           << results.overall_success_rate << "%</p>\n";
    
    html << "<h2>Test Results</h2>\n";
    html << "<table>\n";
    html << "<tr><th>Test Name</th><th>Status</th><th>Time (ms)</th><th>Details</th></tr>\n";
    
    for (const auto& result : results.detailed_results) {
        std::string status_class;
        std::string status_text;
        
        switch (result.status) {
            case TestStatus::PASSED: 
                status_class = "pass"; 
                status_text = "PASSED"; 
                break;
            case TestStatus::FAILED: 
                status_class = "fail"; 
                status_text = "FAILED"; 
                break;
            case TestStatus::SKIPPED: 
                status_class = "skip"; 
                status_text = "SKIPPED"; 
                break;
            default:
                status_class = "fail";
                status_text = "ERROR";
                break;
        }
        
        html << "<tr>\n";
        html << "<td>" << result.test_name << "</td>\n";
        html << "<td class='" << status_class << "'>" << status_text << "</td>\n";
        html << "<td>" << std::fixed << std::setprecision(1) << result.execution_time_ms << "</td>\n";
        html << "<td>" << (result.error_message.empty() ? "-" : result.error_message) << "</td>\n";
        html << "</tr>\n";
    }
    
    html << "</table>\n";
    html << "</body>\n</html>\n";
    
    html.close();
    
    auto& logger = turbo_snail::utils::Logger::instance();
    logger.info("📊 HTML report generated: " + filename);
}

void TurboSnailTestSuite::generate_json_report(const TestSuiteResult& results) {
    std::string filename = config_.output_directory + "/test_report.json";
    std::ofstream json(filename);
    
    json << "{\n";
    json << "  \"test_summary\": {\n";
    json << "    \"total_tests\": " << results.total_tests << ",\n";
    json << "    \"passed_tests\": " << results.passed_tests << ",\n";
    json << "    \"failed_tests\": " << results.failed_tests << ",\n";
    json << "    \"skipped_tests\": " << results.skipped_tests << ",\n";
    json << "    \"success_rate\": " << std::fixed << std::setprecision(2) << results.overall_success_rate << ",\n";
    json << "    \"execution_time_seconds\": " << std::fixed << std::setprecision(3) << results.total_execution_time_seconds << "\n";
    json << "  },\n";
    
    json << "  \"test_results\": [\n";
    
    for (size_t i = 0; i < results.detailed_results.size(); ++i) {
        const auto& result = results.detailed_results[i];
        
        json << "    {\n";
        json << "      \"name\": \"" << result.test_name << "\",\n";
        json << "      \"status\": \"";
        
        switch (result.status) {
            case TestStatus::PASSED: json << "PASSED"; break;
            case TestStatus::FAILED: json << "FAILED"; break;
            case TestStatus::SKIPPED: json << "SKIPPED"; break;
            case TestStatus::ERROR: json << "ERROR"; break;
            case TestStatus::TIMEOUT: json << "TIMEOUT"; break;
        }
        
        json << "\",\n";
        json << "      \"execution_time_ms\": " << std::fixed << std::setprecision(1) << result.execution_time_ms << ",\n";
        json << "      \"error_message\": \"" << result.error_message << "\",\n";
        json << "      \"model_file\": \"" << result.model_file << "\",\n";
        json << "      \"gcode_lines\": " << result.gcode_lines << "\n";
        json << "    }";
        
        if (i < results.detailed_results.size() - 1) {
            json << ",";
        }
        
        json << "\n";
    }
    
    json << "  ]\n";
    json << "}\n";
    
    json.close();
    
    auto& logger = turbo_snail::utils::Logger::instance();
    logger.info("📊 JSON report generated: " + filename);
}

} // namespace testing
} // namespace turbo_snail