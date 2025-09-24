#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>

#include <gtest/gtest.h>
#include "../../output/printer/monitoring/live_monitoring_system.hpp"
#include "../../output/printer/control/remote_control_system.hpp"
#include "../../output/printer/queue/print_queue_manager.hpp"

namespace turbo_snail::tests {

// Test data structures
struct MockPrinterData {
    std::string printer_id;
    std::string name;
    std::string model;
    std::string ip_address;
    int port;
    bool is_connected;
    bool supports_temperature_control;
    bool supports_multi_material;
    double max_temperature;
    double build_volume_x;
    double build_volume_y;
    double build_volume_z;
};

struct TestJobData {
    std::string job_id;
    std::string name;
    std::string gcode_file_path;
    double estimated_time_hours;
    double estimated_filament_grams;
    queue::JobPriority priority;
    std::string required_printer_model;
};

struct MonitoringTestData {
    std::string printer_id;
    std::vector<monitoring::TemperatureData> temperature_history;
    std::vector<monitoring::PrintProgress> progress_history;
    std::vector<monitoring::PrinterMetrics> metrics_history;
    std::vector<monitoring::Alert> alerts;
};

// Test environment setup
class PrinterConnectivityTestEnvironment : public ::testing::Environment {
public:
    void SetUp() override;
    void TearDown() override;

    static void SetupMockPrinters();
    static void SetupTestJobs();
    static void SetupMonitoringData();
    static void CleanupTestData();

    static std::vector<MockPrinterData> mock_printers;
    static std::vector<TestJobData> test_jobs;
    static std::map<std::string, MonitoringTestData> monitoring_data;
};

// Live monitoring system tests
class LiveMonitoringSystemTest : public ::testing::Test {
protected:
    void SetUp() override;
    void TearDown() override;

    monitoring::LiveMonitoringSystem& monitoring_system;
    monitoring::MonitoringConfig config;

    // Helper methods
    void CreateTestTemperatureData(const std::string& printer_id, int data_points = 100);
    void CreateTestProgressData(const std::string& printer_id);
    void CreateTestMetricsData(const std::string& printer_id);
    void CreateTestAlerts(const std::string& printer_id);

    void VerifyTemperatureData(const std::string& printer_id);
    void VerifyProgressData(const std::string& printer_id);
    void VerifyMetricsData(const std::string& printer_id);
    void VerifyAlerts(const std::string& printer_id);
};

// Remote control system tests
class RemoteControlSystemTest : public ::testing::Test {
protected:
    void SetUp() override;
    void TearDown() override;

    control::RemoteControlSystem& remote_control_system;
    control::RemoteControlConfig config;

    // Test command helpers
    control::RemoteCommand CreateTemperatureCommand(const std::string& printer_id, double temperature);
    control::RemoteCommand CreateMovementCommand(const std::string& printer_id, const std::string& axis, double position);
    control::RemoteCommand CreatePrintCommand(const std::string& printer_id, const std::string& filename);
    control::RemoteCommand CreateEmergencyStopCommand(const std::string& printer_id);

    // Verification helpers
    void VerifyCommandExecution(const std::string& command_id, control::CommandStatus expected_status);
    void VerifyCommandHistory(const std::string& printer_id, size_t expected_commands);
    void VerifyEmergencyStopFunctionality(const std::string& printer_id);
};

// Print queue manager tests
class PrintQueueManagerTest : public ::testing::Test {
protected:
    void SetUp() override;
    void TearDown() override;

    queue::PrintQueueManager& queue_manager;
    queue::QueueConfig config;

    // Test job helpers
    queue::PrintJob CreateTestJob(const std::string& name, double estimated_time, queue::JobPriority priority = queue::JobPriority::NORMAL);
    queue::PrintJob CreateHighPriorityJob(const std::string& name);
    queue::PrintJob CreateRecurringJob(const std::string& name, std::chrono::hours interval);
    queue::PrintJob CreateJobWithDependencies(const std::string& name, const std::vector<std::string>& dependencies);

    // Test printer helpers
    queue::PrinterLoad CreateTestPrinter(const std::string& printer_id, const std::string& model);
    queue::PrinterLoad CreateBusyPrinter(const std::string& printer_id);
    queue::PrinterLoad CreateIdlePrinter(const std::string& printer_id);

    // Verification helpers
    void VerifyJobOrdering(const std::vector<queue::PrintJob>& jobs);
    void VerifyPrinterAssignment(const std::string& job_id, const std::string& expected_printer_id);
    void VerifyQueueStatistics(const queue::QueueStatistics& stats);
    void VerifyJobDependencies(const queue::PrintJob& job);
};

// Integration tests
class PrinterConnectivityIntegrationTest : public ::testing::Test {
protected:
    void SetUp() override;
    void TearDown() override;

    // Test scenarios
    void TestCompletePrintWorkflow();
    void TestPrinterFailureRecovery();
    void TestMultiPrinterCoordination();
    void TestRealTimeMonitoringDuringPrint();
    void TestEmergencyStopWorkflow();

    // Verification helpers
    void VerifyWorkflowCompletion(const std::string& job_id);
    void VerifyDataConsistency();
    void VerifySystemResponsiveness();
};

// Performance tests
class PrinterConnectivityPerformanceTest : public ::testing::Test {
protected:
    void SetUp() override;
    void TearDown() override;

    // Performance test scenarios
    void TestMonitoringPerformanceWithMultiplePrinters(int printer_count);
    void TestQueueManagementWithLargeJobCount(int job_count);
    void TestCommandThroughputUnderLoad();
    void TestMemoryUsageWithExtendedMonitoring();

    // Performance measurement helpers
    std::chrono::milliseconds MeasureMonitoringLatency();
    std::chrono::milliseconds MeasureQueueProcessingTime(int job_count);
    double MeasureCommandSuccessRate(int command_count);
    size_t MeasureMemoryUsage();

    // Performance thresholds
    static constexpr std::chrono::milliseconds MAX_MONITORING_LATENCY{100};
    static constexpr std::chrono::milliseconds MAX_QUEUE_PROCESSING_TIME{1000};
    static constexpr double MIN_COMMAND_SUCCESS_RATE{95.0};
    static constexpr size_t MAX_MEMORY_USAGE_MB{512};
};

// Stress tests
class PrinterConnectivityStressTest : public ::testing::Test {
protected:
    void SetUp() override;
    void TearDown() override;

    // Stress test scenarios
    void TestConcurrentPrinterMonitoring(int concurrent_printers);
    void TestHighFrequencyCommandExecution(int commands_per_second);
    void TestLargeScaleQueueOperations(int queue_size);
    void TestExtendedSystemStability(int duration_hours);

    // Stress test helpers
    void GenerateMonitoringLoad(int printer_count, int duration_minutes);
    void GenerateCommandLoad(int command_count, int concurrent_threads);
    void GenerateQueueLoad(int job_count, int submission_rate_per_second);
    void MonitorSystemResources();

    // Stress verification
    void VerifySystemStability();
    void VerifyNoMemoryLeaks();
    void VerifyNoDeadlocks();
};

// Mock printer interface for testing
class MockPrinterInterface : public communication::PrinterInterface {
public:
    MockPrinterInterface(const std::string& printer_id, bool should_succeed = true);
    ~MockPrinterInterface() = default;

    // Interface implementation
    bool connect(const ConnectionConfig& config) override;
    bool disconnect() override;
    bool is_connected() const override;
    bool reconnect() override;

    PrinterCapabilities get_capabilities() const override;
    std::string get_printer_info() const override;
    std::string get_firmware_version() const override;
    std::string get_serial_number() const override;

    PrinterStatus get_status() const override;
    bool update_status() override;
    std::vector<std::string> get_errors() const override;
    std::vector<std::string> get_warnings() const override;

    // Print control
    bool start_print(const std::string& filename) override;
    bool pause_print() override;
    bool resume_print() override;
    bool stop_print() override;
    bool emergency_stop() override;

    // File operations
    std::vector<std::string> list_files() const override;
    bool upload_file(const std::string& local_path, const std::string& remote_path) override;
    bool download_file(const std::string& remote_path, const std::string& local_path) override;
    bool delete_file(const std::string& filename) override;

    // Temperature control
    bool set_extruder_temperature(int extruder_id, double temperature) override;
    bool set_bed_temperature(double temperature) override;
    bool set_chamber_temperature(double temperature) override;
    bool wait_for_temperature(int extruder_id, double temperature, int timeout_ms) override;

    // Movement control
    bool move_axis(const std::string& axis, double position, double speed_mm_per_min) override;
    bool home_axis(const std::string& axis) override;
    bool home_all_axes() override;
    bool extrude(double length_mm, double speed_mm_per_min) override;
    bool retract(double length_mm, double speed_mm_per_min) override;

    // Mock control methods
    void SetShouldSucceed(bool should_succeed);
    void SetSimulatedLatency(std::chrono::milliseconds latency);
    void SetSimulatedFailureRate(double failure_rate);
    void SimulateConnectionLoss();

    // Test statistics
    struct MockStats {
        size_t connect_calls = 0;
        size_t disconnect_calls = 0;
        size_t command_calls = 0;
        size_t failed_commands = 0;
        std::chrono::milliseconds total_latency{0};
    };

    MockStats GetStats() const;
    void ResetStats();

private:
    std::string printer_id_;
    std::atomic<bool> connected_{false};
    std::atomic<bool> should_succeed_{true};
    std::atomic<std::chrono::milliseconds> simulated_latency_{0};
    std::atomic<double> failure_rate_{0.0};
    mutable MockStats stats_;
    mutable std::mutex stats_mutex_;

    void SimulateNetworkOperation();
    bool ShouldSimulateFailure() const;
};

// Test utilities
class TestUtilities {
public:
    // Data generation
    static monitoring::TemperatureData GenerateRandomTemperatureData();
    static monitoring::PrintProgress GenerateRandomProgressData();
    static monitoring::PrinterMetrics GenerateRandomMetricsData();
    static monitoring::Alert GenerateRandomAlert();
    static queue::PrintJob GenerateRandomPrintJob();
    static MockPrinterData GenerateRandomPrinterData();

    // File system utilities
    static std::string CreateTemporaryGCodeFile(const std::string& content = "");
    static void CleanupTemporaryFiles();
    static std::string CreateTestConfigurationFile();

    // Time utilities
    static std::chrono::system_clock::time_point GetRandomFutureTime();
    static std::chrono::system_clock::time_point GetRandomPastTime();

    // Assertion helpers
    static void AssertTemperatureDataValid(const monitoring::TemperatureData& data);
    static void AssertProgressDataValid(const monitoring::PrintProgress& progress);
    static void AssertMetricsDataValid(const monitoring::PrinterMetrics& metrics);
    static void AssertAlertDataValid(const monitoring::Alert& alert);
    static void AssertJobDataValid(const queue::PrintJob& job);

    // Performance measurement
    template<typename Func>
    static std::chrono::milliseconds MeasureExecutionTime(Func&& func) {
        auto start = std::chrono::high_resolution_clock::now();
        func();
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    }

    static size_t GetMemoryUsage();
    static bool IsMemoryUsageStable(size_t initial_usage, size_t current_usage, size_t threshold_mb = 10);
};

// Test fixtures
class PrinterConnectivityTestFixture : public ::testing::Test {
protected:
    std::vector<std::unique_ptr<MockPrinterInterface>> mock_printers;
    std::vector<std::string> test_printer_ids;

    void SetUp() override;
    void TearDown() override;

    void AddMockPrinter(const std::string& printer_id, bool should_succeed = true);
    void RemoveMockPrinter(const std::string& printer_id);
    MockPrinterInterface* GetMockPrinter(const std::string& printer_id);

    void SimulatePrinterActivity(const std::string& printer_id, int command_count);
    void SimulatePrinterFailure(const std::string& printer_id);
    void SimulateNetworkIssues(const std::string& printer_id);
};

// Custom test listeners
class TestExecutionListener : public ::testing::EmptyTestEventListener {
public:
    void OnTestStart(const ::testing::TestInfo& test_info) override;
    void OnTestEnd(const ::testing::TestInfo& test_info) override;
    void OnTestPartResult(const ::testing::TestPartResult& result) override;

private:
    void LogTestStart(const ::testing::TestInfo& test_info);
    void LogTestEnd(const ::testing::TestInfo& test_info);
    void LogTestFailure(const ::testing::TestPartResult& result);
};

// Test parameter generators
class TestParameterGenerator {
public:
    static std::vector<int> GeneratePrinterCounts();
    static std::vector<int> GenerateJobCounts();
    static std::vector<std::chrono::milliseconds> GenerateLatencies();
    static std::vector<double> GenerateFailureRates();
    static std::vector<queue::JobPriority> GenerateJobPriorities();
    static std::vector<monitoring::Alert::Severity> GenerateAlertSeverities();
};

// Test result collectors
class TestResultCollector {
public:
    struct TestResult {
        std::string test_name;
        bool passed;
        std::chrono::milliseconds execution_time;
        std::string error_message;
        size_t memory_usage_mb;
    };

    static void AddResult(const TestResult& result);
    static std::vector<TestResult> GetResults();
    static void ClearResults();
    static void SaveResultsToFile(const std::string& filename);
    static void PrintSummary();

private:
    static std::vector<TestResult> results;
    static std::mutex results_mutex;
};

// Integration test scenarios
class IntegrationTestScenarios {
public:
    // Workflow scenarios
    static void ExecutePrintFromQueueToCompletion();
    static void ExecuteMultiPrinterPrintWorkflow();
    static void ExecutePrinterFailureAndRecovery();
    static void ExecuteEmergencyStopAndRestart();

    // Monitoring scenarios
    static void ExecuteContinuousMonitoringScenario();
    static void ExecuteAlertGenerationAndHandling();
    static void ExecuteDataExportAndImport();

    // Performance scenarios
    static void ExecuteHighThroughputScenario();
    static void ExecuteLargeScaleMonitoringScenario();
    static void ExecuteStressTestScenario();

    // Validation helpers
    static bool ValidateWorkflowExecution();
    static bool ValidateDataIntegrity();
    static bool ValidateSystemStability();
};

} // namespace turbo_snail::tests