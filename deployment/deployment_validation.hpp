#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>

namespace TurboSnail {
namespace Deployment {

/**
 * Deployment Validation System
 *
 * Provides comprehensive validation and testing for all deployment scenarios
 * including installation verification, performance testing, and compliance checking.
 */
class DeploymentValidator {
public:
    struct ValidationResult {
        bool isValid = true;
        std::string testName;
        std::string description;
        std::vector<std::string> messages;
        std::vector<std::string> warnings;
        std::vector<std::string> errors;
        double score = 100.0;
        std::chrono::system_clock::time_point executedAt;
    };

    struct DeploymentMetrics {
        std::string deploymentId;
        std::string environment;
        std::chrono::system_clock::time_point deploymentTime;
        double deploymentDuration;
        int totalTests;
        int passedTests;
        int failedTests;
        double averageResponseTime;
        double peakMemoryUsage;
        double cpuUtilization;
        std::map<std::string, std::string> additionalMetrics;
    };

    struct SecurityScan {
        std::string scanId;
        std::string component;
        std::vector<std::string> vulnerabilities;
        std::vector<std::string> warnings;
        std::vector<std::string> recommendations;
        int severityScore = 0;
        bool passedScan = true;
        std::chrono::system_clock::time_point scanTime;
    };

    using ProgressCallback = std::function<void(int, const std::string&)>;
    using CompletionCallback = std::function<void(bool, const std::string&)>;

    DeploymentValidator();
    ~DeploymentValidator();

    // Basic Installation Validation
    ValidationResult validateInstallation(const std::string& installPath);
    ValidationResult validateDependencies();
    ValidationResult validateConfiguration();
    ValidationResult validateFilePermissions();
    ValidationResult validateDiskSpace(int64_t requiredSpace = 1024 * 1024 * 1024); // 1GB
    ValidationResult validateNetworkConnectivity();
    ValidationResult validateSystemRequirements();

    // Component Validation
    ValidationResult validateCoreEngine();
    ValidationResult validateGUIComponents();
    ValidationResult validatePluginSystem();
    ValidationResult validateAPIEndpoints();
    ValidationResult validateDatabaseConnection();
    ValidationResult validateCacheSystem();
    ValidationResult validateLoggingSystem();
    ValidationResult validateSecuritySettings();

    // Performance Validation
    ValidationResult validateStartupTime();
    ValidationResult validateMemoryUsage();
    ValidationResult validateCPUUtilization();
    ValidationResult validateDiskIOPerformance();
    ValidationResult validateNetworkPerformance();
    ValidationResult validateConcurrencyHandling();
    ValidationResult validateResourceLimits();
    ValidationResult validateScalability();

    // Security Validation
    SecurityScan performSecurityScan();
    ValidationResult validateAuthentication();
    ValidationResult validateAuthorization();
    ValidationResult validateDataEncryption();
    ValidationResult validateInputValidation();
    ValidationResult validateOutputSanitization();
    ValidationResult validateSessionManagement();
    ValidationResult validateCSRFProtection();
    ValidationResult validateXSSProtection();
    ValidationResult validateSQLInjectionProtection();

    // Compliance Validation
    ValidationResult validateGDPRCompliance();
    ValidationResult validateHIPAACompliance();
    ValidationResult validateSOC2Compliance();
    ValidationResult validateISO27001Compliance();
    ValidationResult validateDataRetention();
    ValidationResult validateAuditLogging();
    ValidationResult validatePrivacySettings();
    ValidationResult validateConsentManagement();

    // Integration Validation
    ValidationResult validateThirdPartyIntegrations();
    ValidationResult validateCloudServices();
    ValidationResult validateExternalAPIs();
    ValidationResult validateFileAssociations();
    ValidationResult validatePrinterConnections();
    ValidationResult validateUpdateMechanism();
    ValidationResult validateBackupSystem();
    ValidationResult validateRecoveryProcedures();

    // End-to-End Testing
    ValidationResult validateEndToEndWorkflow(const std::string& testModelPath);
    ValidationResult validateSlicingPipeline();
    ValidationResult validateGCodeGeneration();
    ValidationResult validateModelLoading();
    ValidationResult validateSettingsApplication();
    ValidationResult validateExportFunctionality();
    ValidationResult validateImportFunctionality();

    // Load Testing
    ValidationResult validateHighLoadScenarios();
    ValidationResult validateStressTesting();
    ValidationResult validateDurabilityTesting();
    ValidationResult validateFailureRecovery();
    ValidationResult validateRollbackProcedures();

    // Deployment Scenarios
    ValidationResult validateFreshInstallation();
    ValidationResult validateUpgradeInstallation();
    ValidationResult validateMigrationProcedures();
    ValidationResult validateUninstallationProcess();
    ValidationResult validateRepairFunctionality();

    // Comprehensive Validation Suite
    std::vector<ValidationResult> runComprehensiveValidation(ProgressCallback progress = nullptr);
    bool runAutomatedValidation(CompletionCallback callback = nullptr);
    DeploymentMetrics generateDeploymentReport();
    bool createValidationReport(const std::string& outputPath, const std::string& format = "json");

    // Monitoring and Continuous Validation
    void startContinuousMonitoring();
    void stopContinuousMonitoring();
    ValidationResult runScheduledValidation();
    void setAlertThresholds(const std::map<std::string, double>& thresholds);
    void configureAlerting(const std::map<std::string, std::string>& alertConfig);

    // Regression Testing
    ValidationResult runRegressionTests();
    ValidationResult validateFeatureParity();
    ValidationResult validateBackwardCompatibility();
    ValidationResult validateForwardCompatibility();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;

    // Internal validation helpers
    bool checkFileExists(const std::string& filePath);
    bool checkProcessRunning(const std::string& processName);
    bool checkPortAvailable(int port);
    bool checkServiceRunning(const std::string& serviceName);
    double measureStartupTime();
    double measureMemoryUsage();
    double measureCPUUsage();
    std::vector<std::string> executeCommand(const std::string& command);
    bool validateJSON(const std::string& jsonString);
    bool validateXML(const std::string& xmlString);
    bool validateConfigurationFile(const std::string& configPath);
};

// Performance Benchmarking System
class PerformanceBenchmark {
public:
    struct BenchmarkResult {
        std::string testName;
        double duration;
        double memoryUsage;
        double cpuUsage;
        int threadCount;
        bool passed = true;
        std::string details;
        std::chrono::system_clock::time_point timestamp;
    };

    PerformanceBenchmark();
    ~PerformanceBenchmark();

    BenchmarkResult benchmarkFileLoading(const std::string& modelPath);
    BenchmarkResult benchmarkSlicing(const std::string& modelPath);
    BenchmarkResult benchmarkGCodeGeneration(const std::string& modelPath);
    BenchmarkResult benchmarkMemoryOperations();
    BenchmarkResult benchmarkNetworkOperations();
    BenchmarkResult benchmarkDatabaseOperations();
    BenchmarkResult benchmarkCacheOperations();
    BenchmarkResult benchmarkParallelProcessing();
    BenchmarkResult benchmarkGPUAcceleration();

    std::vector<BenchmarkResult> runCompleteBenchmarkSuite(ProgressCallback progress = nullptr);
    bool compareWithBaseline(const std::vector<BenchmarkResult>& results);
    void generateBenchmarkReport(const std::string& outputPath);
    void setPerformanceThresholds(const std::map<std::string, double>& thresholds);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Deployment Testing Framework
class DeploymentTestRunner {
public:
    struct TestCase {
        std::string name;
        std::string description;
        std::function<bool()> testFunction;
        std::vector<std::string> dependencies;
        int timeout = 60; // seconds
        bool critical = false;
    };

    struct TestSuite {
        std::string suiteName;
        std::vector<TestCase> testCases;
        std::map<std::string, std::string> environment;
        bool parallelExecution = false;
    };

    struct TestResult {
        std::string testCase;
        bool passed;
        double duration;
        std::string errorMessage;
        std::string stackTrace;
        std::chrono::system_clock::time_point executionTime;
    };

    DeploymentTestRunner();
    ~DeploymentTestRunner();

    void addTestSuite(const TestSuite& suite);
    void addTestCase(const std::string& suiteName, const TestCase& testCase);
    void removeTestCase(const std::string& suiteName, const std::string& testCaseName);
    std::vector<TestResult> runTestSuite(const std::string& suiteName, ProgressCallback progress = nullptr);
    std::vector<TestResult> runAllTests(ProgressCallback progress = nullptr);
    void runTestContinuously(const std::string& suiteName, int intervalSeconds);
    void stopContinuousTesting();

    void setTestEnvironment(const std::map<std::string, std::string>& environment);
    void setTestTimeout(int timeoutSeconds);
    void enableParallelExecution(bool enabled);
    void generateTestReport(const std::string& outputPath, const std::string& format = "junit");

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Compliance Auditor
class ComplianceAuditor {
public:
    struct ComplianceCheck {
        std::string standard;
        std::string requirement;
        bool compliant = true;
        std::string evidence;
        std::vector<std::string> findings;
        std::string recommendation;
        std::chrono::system_clock::time_point checkedAt;
    };

    struct ComplianceReport {
        std::string reportId;
        std::string standard;
        double overallScore = 100.0;
        std::vector<ComplianceCheck> checks;
        std::vector<std::string> criticalFindings;
        std::vector<std::string> recommendations;
        std::chrono::system_clock::time_point generatedAt;
        bool isCompliant = true;
    };

    ComplianceAuditor();
    ~ComplianceAuditor();

    ComplianceReport auditGDPRCompliance();
    ComplianceReport auditHIPAACompliance();
    ComplianceReport auditSOC2Compliance();
    ComplianceReport auditISO27001Compliance();
    ComplianceReport auditPCIDSSCompliance();
    ComplianceReport auditCustomCompliance(const std::string& standardName, const std::vector<std::string>& requirements);

    void configureComplianceFramework(const std::map<std::string, std::string>& config);
    void scheduleComplianceAudits(const std::string& schedule);
    void generateComplianceCertificate(const std::string& outputPath);
    bool remediateComplianceIssues(const std::vector<std::string>& issueIds);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Deployment Monitoring System
class DeploymentMonitor {
public:
    struct HealthStatus {
        std::string component;
        bool isHealthy = true;
        std::string status;
        double cpuUsage = 0.0;
        double memoryUsage = 0.0;
        double diskUsage = 0.0;
        std::string lastCheck;
        std::vector<std::string> issues;
    };

    struct Alert {
        std::string alertId;
        std::string severity; // critical, warning, info
        std::string component;
        std::string message;
        std::chrono::system_clock::time_point timestamp;
        bool isResolved = false;
        std::string resolution;
    };

    DeploymentMonitor();
    ~DeploymentMonitor();

    void startMonitoring();
    void stopMonitoring();
    void addComponentToMonitor(const std::string& componentName, const std::map<std::string, std::string>& config);
    void removeComponentFromMonitor(const std::string& componentName);
    std::vector<HealthStatus> getHealthStatus();
    std::vector<Alert> getActiveAlerts();
    void setHealthThresholds(const std::map<std::string, double>& thresholds);
    void configureAlerting(const std::map<std::string, std::string>& alertConfig);
    void acknowledgeAlert(const std::string& alertId);
    void resolveAlert(const std::string& alertId);
    bool generateHealthReport(const std::string& outputPath);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace Deployment
} // namespace TurboSnail