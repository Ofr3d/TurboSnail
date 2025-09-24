#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>
#include <chrono>

#include "../discovery/printer_discovery_manager.hpp"
#include "../management/printer_manager.hpp"
#include "../protocols/bambu_protocol.hpp"
#include "../protocols/prusa_protocol.hpp"
#include "../protocols/klipper_protocol.hpp"
#include "../integration/profile_integration.hpp"
#include "../../ui/imgui/printer_discovery_wizard.hpp"
#include "../../ui/imgui/printer_list_panel.hpp"
#include "../../ui/imgui/printer_health_dashboard.hpp"

namespace turbo_snail::printer::integration {

// Integration test scenarios
enum class TestScenario {
    BASIC_DISCOVERY,
    MULTI_PRINTER_MANAGEMENT,
    PROFILE_SYNC,
    HEALTH_MONITORING,
    JOB_QUEUE_MANAGEMENT,
    COMMUNICATION_PROTOCOLS,
    END_TO_END_WORKFLOW
};

// Test result
struct TestResult {
    std::string test_name;
    bool success = false;
    std::string error_message;
    std::chrono::milliseconds duration{0};
    std::map<std::string, std::string> metrics;
    std::vector<std::string> warnings;
};

// Test configuration
struct TestConfig {
    TestScenario scenario;
    std::string network_range = "192.168.1.0/24";
    std::chrono::seconds timeout{30};
    bool enable_detailed_logging = true;
    bool generate_report = true;
    std::string report_file = "test_report.html";
};

// Comprehensive integration test system
class PrinterIntegrationTest {
public:
    PrinterIntegrationTest();
    ~PrinterIntegrationTest();

    // Test execution
    std::vector<TestResult> run_all_tests();
    TestResult run_test_scenario(TestScenario scenario);
    TestResult run_custom_test(const std::function<void()>& test_function, const std::string& test_name);

    // Test scenarios
    TestResult test_basic_discovery();
    TestResult test_multi_printer_management();
    TestResult test_profile_synchronization();
    TestResult test_health_monitoring();
    TestResult test_job_queue_management();
    TestResult test_communication_protocols();
    TestResult test_end_to_end_workflow();

    // Test configuration
    void set_test_config(const TestConfig& config);
    TestConfig get_test_config() const;
    void enable_parallel_execution(bool enable);
    void set_timeout(const std::chrono::seconds& timeout);

    // Reporting
    bool generate_test_report(const std::string& file_path);
    std::string get_test_summary() const;
    std::map<TestScenario, TestResult> get_test_results() const;

    // Monitoring and metrics
    std::map<std::string, double> get_performance_metrics() const;
    std::map<std::string, int> get_success_counts() const;
    std::vector<std::string> get_test_warnings() const;

    // Cleanup
    void cleanup_test_data();
    void reset_test_environment();

private:
    // Test state
    std::map<TestScenario, TestResult> test_results_;
    std::vector<std::string> test_warnings_;
    TestConfig current_config_;
    bool parallel_execution_enabled_ = false;

    // System components
    std::unique_ptr<PrinterDiscoveryManager> discovery_manager_;
    std::unique_ptr<PrinterManager> printer_manager_;
    std::unique_ptr<ProfileIntegrationService> profile_integration_;

    // Test data
    std::vector<discovery::DiscoveredPrinter> test_printers_;
    std::vector<management::ManagedPrinter> managed_printers_;
    std::vector<std::string> created_test_ids_;

    // Metrics
    std::map<std::string, double> performance_metrics_;
    std::chrono::system_clock::time_point test_start_time_;
    std::chrono::system_clock::time_point test_end_time_;

    // Logging
    bool detailed_logging_enabled_ = false;
    std::vector<std::string> test_logs_;

    // Private methods
    void initialize_test_environment();
    void shutdown_test_environment();

    TestResult execute_test(const std::function<void()>& test_function, const std::string& test_name);
    void log_test_message(const std::string& message);
    void record_metric(const std::string& metric_name, double value);
    void add_test_warning(const std::string& warning);

    // Test utilities
    discovery::DiscoveredPrinter create_test_printer(const std::string& manufacturer, const std::string& model);
    management::ManagedPrinter create_test_managed_printer(const discovery::DiscoveredPrinter& printer);
    std::string generate_test_id(const std::string& prefix);

    // Validation helpers
    bool validate_printer_discovery(const std::vector<discovery::DiscoveredPrinter>& printers);
    bool validate_printer_management(const management::ManagedPrinter& printer);
    bool validate_profile_integration(const std::string& printer_id, const std::string& profile_name);
    bool validate_health_monitoring(const std::string& printer_id);
    bool validate_job_queue(const std::vector<management::QueueItem>& jobs);

    // Performance measurement
    template<typename Func>
    std::chrono::milliseconds measure_execution_time(Func&& func) {
        auto start = std::chrono::high_resolution_clock::now();
        func();
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    }

    // Report generation
    std::string generate_html_report() const;
    std::string generate_json_report() const;
    std::string generate_summary_statistics() const;

    // Cleanup helpers
    void remove_test_printer(const std::string& printer_id);
    void clear_test_data();
};

// End-to-end workflow test
class EndToEndWorkflowTest {
public:
    struct WorkflowResult {
        bool discovery_success = false;
        bool configuration_success = false;
        bool profile_sync_success = false;
        bool job_submission_success = false;
        bool monitoring_success = false;
        std::chrono::milliseconds total_duration{0};
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
    };

    static WorkflowResult run_complete_workflow();
    static WorkflowResult run_workflow_with_simulated_printers();
    static WorkflowResult run_stress_test(int printer_count);

private:
    static discovery::DiscoveredPrinter simulate_printer_discovery();
    static management::ManagedPrinter simulate_printer_setup(const discovery::DiscoveredPrinter& printer);
    static bool simulate_print_job_submission(const std::string& printer_id);
    static bool simulate_health_monitoring(const std::string& printer_id);
};

// Real-world printer test (requires actual printers on network)
class RealPrinterTest {
public:
    struct RealPrinterTestResult {
        std::string printer_id;
        std::string printer_type;
        bool connection_success = false;
        bool communication_success = false;
        bool feature_compatibility = false;
        std::vector<std::string> supported_features;
        std::vector<std::string> unsupported_features;
        std::string error_message;
        std::chrono::milliseconds response_time{0};
    };

    static std::vector<RealPrinterTestResult> test_network_printers(const std::string& network_range);
    static RealPrinterTestResult test_specific_printer(const std::string& ip_address, int port = 80);
    static std::vector<std::string> find_available_printers(const std::string& network_range);
    static bool test_printer_compatibility(const std::string& ip_address, int port);

private:
    static RealPrinterTestResult test_bambu_printer(const std::string& ip_address);
    static RealPrinterTestResult test_prusa_printer(const std::string& ip_address);
    static RealPrinterTestResult test_klipper_printer(const std::string& ip_address);
    static RealPrinterTestResult test_generic_printer(const std::string& ip_address);
};

// UI Integration test
class UIIntegrationTest {
public:
    static bool test_discovery_wizard_workflow();
    static bool test_printer_list_functionality();
    static bool test_health_dashboard_display();
    static bool test_configuration_panel();
    static bool test_multi_printer_management_ui();

private:
    static bool simulate_user_interaction();
    static bool validate_ui_state_consistency();
    static bool test_ui_performance();
};

// Performance benchmark
class PerformanceBenchmark {
public:
    struct BenchmarkResult {
        std::string benchmark_name;
        double execution_time_ms = 0.0;
        double memory_usage_mb = 0.0;
        double cpu_usage_percent = 0.0;
        bool success = false;
        std::string error_message;
    };

    static std::vector<BenchmarkResult> run_discovery_benchmarks();
    static std::vector<BenchmarkResult> run_management_benchmarks();
    static std::vector<BenchmarkResult> run_communication_benchmarks();
    static std::vector<BenchmarkResult> run_ui_benchmarks();

    static BenchmarkResult benchmark_discovery_speed();
    static BenchmarkResult benchmark_concurrent_connections();
    static BenchmarkResult benchmark_large_printer_fleet();
    static BenchmarkResult benchmark_ui_responsiveness();

private:
    static std::vector<discovery::DiscoveredPrinter> generate_test_printers(int count);
    static void measure_system_resources(double& memory_mb, double& cpu_percent);
};

// Compatibility test
class CompatibilityTest {
public:
    struct CompatibilityMatrix {
        std::map<std::string, std::vector<std::string>> manufacturer_support;
        std::map<std::string, std::vector<std::string>> protocol_support;
        std::map<std::string, std::vector<std::string>> feature_support;
        std::vector<std::string> known_issues;
    };

    static CompatibilityMatrix generate_compatibility_matrix();
    static bool test_printer_compatibility(const discovery::DiscoveredPrinter& printer);
    static std::vector<std::string> get_compatibility_issues(const discovery::DiscoveredPrinter& printer);
    static bool check_minimum_requirements(const discovery::DiscoveredPrinter& printer);
};

// Stress test
class StressTest {
public:
    struct StressTestResult {
        bool success = false;
        int printers_handled = 0;
        int connections_succeeded = 0;
        int connections_failed = 0;
        double average_response_time = 0.0;
        std::chrono::milliseconds total_duration{0};
        std::vector<std::string> errors;
        std::map<std::string, int> error_counts;
    };

    static StressTestResult run_connection_stress_test(int printer_count);
    static StressTestResult run_discovery_stress_test(int network_size);
    static StressTestResult run_management_stress_test(int printer_count);
    static StressTestResult run_ui_stress_test(int operations_count);

private:
    static std::vector<std::string> generate_test_network(int size);
    static std::vector<discovery::DiscoveredPrinter> generate_test_printer_data(int count);
    static void simulate_concurrent_operations(int operation_count);
};

} // namespace turbo_snail::printer::integration