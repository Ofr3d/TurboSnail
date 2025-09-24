/**
 * @file plugin_validation.hpp
 * @brief Plugin validation and security system for marketplace
 *
 * This file implements the plugin validation system which ensures plugin
 * security, quality, and compliance with marketplace standards.
 */

#ifndef TURBOSNAIL_PLUGIN_VALIDATION_HPP
#define TURBOSNAIL_PLUGIN_VALIDATION_HPP

#include "marketplace_web_interface.hpp"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>
#include <filesystem>

namespace turbo_snail {
namespace marketplace {

/**
 * @brief Validation result for plugins
 */
struct ValidationResult {
    bool is_valid;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    std::vector<std::string> recommendations;
    int score; // 0-100
    std::string validation_id;
    std::string validated_at;
    std::string validator_version;
    std::unordered_map<std::string, bool> check_results;
    std::unordered_map<std::string, std::string> check_details;
};

/**
 * @brief Security scan result
 */
struct SecurityScanResult {
    bool is_secure;
    std::vector<std::string> vulnerabilities;
    std::vector<std::string> suspicious_patterns;
    std::vector<std::string> malware_signatures;
    std::unordered_map<std::string, int> risk_levels; // "low", "medium", "high", "critical"
    std::string scan_id;
    std::string scanned_at;
    std::string scanner_version;
    std::vector<std::string> files_scanned;
    std::unordered_map<std::string, std::vector<std::string>> file_issues;
};

/**
 * @brief Performance test result
 */
struct PerformanceTestResult {
    bool performance_acceptable;
    double load_time_ms;
    double memory_usage_mb;
    double cpu_usage_percent;
    std::vector<std::string> performance_issues;
    std::vector<std::string> optimization_suggestions;
    std::string test_id;
    std::string tested_at;
    std::unordered_map<std::string, double> metrics;
    std::unordered_map<std::string, std::string> benchmark_results;
};

/**
 * @brief Compatibility test result
 */
struct CompatibilityTestResult {
    bool is_compatible;
    std::vector<std::string> compatible_versions;
    std::vector<std::string> incompatible_versions;
    std::vector<std::string> compatibility_issues;
    std::string minimum_turbosnail_version;
    std::string recommended_turbosnail_version;
    std::string test_id;
    std::string tested_at;
    std::unordered_map<std::string, bool> version_tests;
};

/**
 * @brief Code quality analysis result
 */
struct CodeQualityResult {
    bool quality_acceptable;
    double maintainability_score; // 0-100
    double complexity_score; // 0-100 (lower is better)
    double coverage_percentage;
    std::vector<std::string> code_smells;
    std::vector<std::string> duplications;
    std::vector<std::string> style_violations;
    std::string analysis_id;
    std::string analyzed_at;
    std::unordered_map<std::string, int> quality_metrics;
    std::unordered_map<std::string, std::vector<std::string>> file_quality_issues;
};

/**
 * @brief Validation rule configuration
 */
struct ValidationRule {
    std::string id;
    std::string name;
    std::string description;
    std::string category; // "security", "performance", "quality", "compatibility"
    bool is_enabled;
    bool is_required;
    int severity; // 1-5 (5 being most severe)
    std::string check_type; // "static", "dynamic", "manual", "automated"
    std::vector<std::string> file_patterns;
    std::vector<std::string> exclude_patterns;
    std::unordered_map<std::string, std::string> parameters;
    std::string condition_script; // For custom validation logic
};

/**
 * @brief Plugin validation system
 */
class PluginValidationSystem {
public:
    static PluginValidationSystem& getInstance();

    // System lifecycle
    bool initialize(const std::string& config_path = "");
    void shutdown();
    bool isInitialized() const;

    // Main validation workflow
    ValidationResult validatePlugin(const std::string& plugin_path, const std::string& plugin_id = "");
    bool validatePluginPackage(const std::string& package_path);
    bool validatePluginMetadata(const std::string& metadata_path);
    bool validatePluginFiles(const std::string& plugin_path);

    // Security scanning
    SecurityScanResult performSecurityScan(const std::string& plugin_path);
    bool scanForMalware(const std::string& file_path);
    bool scanForVulnerabilities(const std::string& code_path);
    bool scanForSuspiciousPatterns(const std::string& file_path);
    bool checkDigitalSignature(const std::string& plugin_path);
    bool verifyPluginIntegrity(const std::string& plugin_path);

    // Performance testing
    PerformanceTestResult performPerformanceTest(const std::string& plugin_path);
    bool measureLoadTime(const std::string& plugin_path);
    bool measureMemoryUsage(const std::string& plugin_path);
    bool measureCpuUsage(const std::string& plugin_path);
    bool runStressTest(const std::string& plugin_path);
    bool runMemoryLeakTest(const std::string& plugin_path);

    // Compatibility testing
    CompatibilityTestResult performCompatibilityTest(const std::string& plugin_path);
    bool testVersionCompatibility(const std::string& plugin_path, const std::string& turbo_snail_version);
    bool testDependencyCompatibility(const std::string& plugin_path);
    bool testApiCompatibility(const std::string& plugin_path);
    bool testPlatformCompatibility(const std::string& plugin_path);

    // Code quality analysis
    CodeQualityResult analyzeCodeQuality(const std::string& plugin_path);
    bool checkCodeStyle(const std::string& code_path);
    bool checkCodeComplexity(const std::string& code_path);
    bool checkTestCoverage(const std::string& plugin_path);
    bool checkDocumentation(const std::string& plugin_path);
    bool checkErrorHandling(const std::string& code_path);

    // Rule management
    bool addValidationRule(const ValidationRule& rule);
    bool updateValidationRule(const std::string& rule_id, const ValidationRule& rule);
    bool deleteValidationRule(const std::string& rule_id);
    ValidationRule getValidationRule(const std::string& rule_id);
    std::vector<ValidationRule> getAllValidationRules();
    std::vector<ValidationRule> getRulesByCategory(const std::string& category);
    bool enableRule(const std::string& rule_id);
    bool disableRule(const std::string& rule_id);

    // Validation profiles
    bool createValidationProfile(const std::string& profile_name, const std::vector<std::string>& rule_ids);
    bool updateValidationProfile(const std::string& profile_name, const std::vector<std::string>& rule_ids);
    bool deleteValidationProfile(const std::string& profile_name);
    std::vector<std::string> getValidationProfiles();
    std::vector<ValidationRule> getProfileRules(const std::string& profile_name);
    bool applyValidationProfile(const std::string& profile_name, const std::string& plugin_path);

    // Validation history
    std::vector<ValidationResult> getValidationHistory(const std::string& plugin_id);
    ValidationResult getLatestValidation(const std::string& plugin_id);
    std::vector<SecurityScanResult> getSecurityScanHistory(const std::string& plugin_id);
    std::vector<PerformanceTestResult> getPerformanceTestHistory(const std::string& plugin_id);
    bool clearValidationHistory(const std::string& plugin_id);

    // Validation reports
    std::string generateValidationReport(const ValidationResult& result);
    std::string generateSecurityReport(const SecurityScanResult& result);
    std::string generatePerformanceReport(const PerformanceTestResult& result);
    std::string generateCompatibilityReport(const CompatibilityTestResult& result);
    std::string generateQualityReport(const CodeQualityResult& result);
    std::string generateComprehensiveReport(const std::string& plugin_id);

    // Automation and scheduling
    bool scheduleAutomaticValidation(const std::string& plugin_path, const std::string& schedule);
    bool cancelScheduledValidation(const std::string& validation_id);
    std::vector<std::string> getScheduledValidations();
    bool runBatchValidation(const std::vector<std::string>& plugin_paths);

    // Integration with marketplace
    bool validateMarketplaceSubmission(const PluginSubmission& submission);
    bool approvePluginSubmission(const std::string& submission_id);
    bool rejectPluginSubmission(const std::string& submission_id, const std::string& reason);
    bool requestPluginChanges(const std::string& submission_id, const std::vector<std::string>& required_changes);

    // Configuration
    void setValidationConfig(const std::string& key, const std::string& value);
    std::string getValidationConfig(const std::string& key) const;
    bool loadValidationConfig(const std::string& config_path);
    bool saveValidationConfig(const std::string& config_path) const;

    // Event callbacks
    void setValidationCompletedCallback(std::function<void(const ValidationResult&)> callback);
    void setSecurityScanCompletedCallback(std::function<void(const SecurityScanResult&)> callback);
    void setPerformanceTestCompletedCallback(std::function<void(const PerformanceTestResult&)> callback);
    void setValidationFailedCallback(std::function<void(const ValidationResult&)> callback);

private:
    PluginValidationSystem();
    ~PluginValidationSystem();
    PluginValidationSystem(const PluginValidationSystem&) = delete;
    PluginValidationSystem& operator=(const PluginValidationSystem&) = delete;

    // Core validation logic
    ValidationResult runValidationRules(const std::string& plugin_path);
    bool executeValidationRule(const ValidationRule& rule, const std::string& plugin_path, ValidationResult& result);
    bool executeStaticAnalysis(const ValidationRule& rule, const std::string& plugin_path, ValidationResult& result);
    bool executeDynamicAnalysis(const ValidationRule& rule, const std::string& plugin_path, ValidationResult& result);
    bool executeCustomValidation(const ValidationRule& rule, const std::string& plugin_path, ValidationResult& result);

    // Security scanning implementation
    bool performStaticSecurityScan(const std::string& plugin_path, SecurityScanResult& result);
    bool performDynamicSecurityScan(const std::string& plugin_path, SecurityScanResult& result);
    bool checkForKnownVulnerabilities(const std::string& file_path, SecurityScanResult& result);
    bool checkForMaliciousPatterns(const std::string& file_path, SecurityScanResult& result);
    bool checkForInsecureCode(const std::string& code_path, SecurityScanResult& result);

    // Performance testing implementation
    bool runLoadPerformanceTest(const std::string& plugin_path, PerformanceTestResult& result);
    bool runMemoryPerformanceTest(const std::string& plugin_path, PerformanceTestResult& result);
    bool runCpuPerformanceTest(const std::string& plugin_path, PerformanceTestResult& result);
    bool benchmarkPlugin(const std::string& plugin_path, PerformanceTestResult& result);

    // Compatibility testing implementation
    bool testWithDifferentVersions(const std::string& plugin_path, CompatibilityTestResult& result);
    bool testDependencyResolution(const std::string& plugin_path, CompatibilityTestResult& result);
    bool testApiContracts(const std::string& plugin_path, CompatibilityTestResult& result);

    // Code quality analysis implementation
    bool analyzeCodeStructure(const std::string& plugin_path, CodeQualityResult& result);
    bool calculateCodeMetrics(const std::string& code_path, CodeQualityResult& result);
    bool checkCodingStandards(const std::string& code_path, CodeQualityResult& result);

    // Utility functions
    std::string generateValidationId();
    std::string generateScanId();
    std::string generateTestId();
    std::string generateAnalysisId();
    bool isFileSafe(const std::string& file_path);
    bool isDirectorySafe(const std::string& dir_path);
    std::vector<std::string> getFilesToValidate(const std::string& plugin_path);
    std::vector<std::string> applyFilePatterns(const std::vector<std::string>& files, const std::vector<std::string>& patterns);
    std::string calculateFileHash(const std::string& file_path);
    bool createValidationSandbox(const std::string& plugin_path);
    bool cleanupValidationSandbox(const std::string& sandbox_path);
    bool validateInSandbox(const std::string& plugin_path, const std::string& sandbox_path);

    // Configuration management
    bool loadDefaultRules();
    bool loadVulnerabilityDatabase();
    bool loadPerformanceBaseline();
    bool updateVulnerabilityDatabase();
    bool updatePerformanceBaseline();

    // Reporting
    std::string formatValidationReport(const ValidationResult& result);
    std::string formatSecurityReport(const SecurityScanResult& result);
    std::string formatPerformanceReport(const PerformanceTestResult& result);
    std::string formatCompatibilityReport(const CompatibilityTestResult& result);
    std::string formatQualityReport(const CodeQualityResult& result);
    std::string exportReportToPdf(const std::string& report_content, const std::string& output_path);
    std::string exportReportToJson(const std::string& report_content, const std::string& output_path);

    // Threading and async operations
    std::unique_ptr<std::thread> m_validation_thread;
    std::condition_variable m_validation_cv;
    mutable std::mutex m_mutex;
    mutable std::mutex m_rules_mutex;
    mutable std::mutex m_history_mutex;

    // System state
    bool m_initialized = false;
    std::filesystem::path m_config_path;
    std::filesystem::path m_sandbox_path;
    std::filesystem::path m_reports_path;

    // Data storage
    std::unordered_map<std::string, ValidationRule> m_validation_rules;
    std::unordered_map<std::string, std::vector<std::string>> m_validation_profiles;
    std::unordered_map<std::string, ValidationResult> m_validation_history;
    std::unordered_map<std::string, SecurityScanResult> m_security_scan_history;
    std::unordered_map<std::string, PerformanceTestResult> m_performance_test_history;
    std::unordered_map<std::string, std::string> m_configuration;

    // Vulnerability database
    std::vector<std::string> m_known_vulnerabilities;
    std::vector<std::string> m_malware_signatures;
    std::vector<std::string> m_suspicious_patterns;

    // Performance baseline
    std::unordered_map<std::string, double> m_performance_baseline;

    // Callbacks
    std::function<void(const ValidationResult&)> m_validation_completed_callback;
    std::function<void(const SecurityScanResult&)> m_security_scan_completed_callback;
    std::function<void(const PerformanceTestResult&)> m_performance_test_completed_callback;
    std::function<void(const ValidationResult&)> m_validation_failed_callback;

    // Validation queue
    std::vector<std::pair<std::string, std::string>> m_validation_queue;
    bool m_validation_running = false;
    bool m_shutdown_requested = false;

    // Constants
    static constexpr int MAX_VALIDATION_TIME_SECONDS = 300;
    static constexpr int MAX_MEMORY_USAGE_MB = 1024;
    static constexpr int MAX_CPU_USAGE_PERCENT = 90;
    static constexpr double MIN_QUALITY_SCORE = 70.0;
    static constexpr int VULNERABILITY_DB_UPDATE_INTERVAL_HOURS = 24;
    static constexpr int SANDBOX_CLEANUP_INTERVAL_HOURS = 6;
};

} // namespace marketplace
} // namespace turbo_snail

#endif // TURBOSNAIL_PLUGIN_VALIDATION_HPP